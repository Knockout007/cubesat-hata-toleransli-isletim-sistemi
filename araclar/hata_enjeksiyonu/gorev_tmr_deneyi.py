"""D4: üç güç görevinden birini bozar, kararın değişmediğini ve bozuk kopyanın kurtarıldığını denetler."""

import random
import re
from collections.abc import Iterator
from dataclasses import dataclass, field

from araclar.hata_enjeksiyonu import oylama_logu
from araclar.hata_enjeksiyonu.oylama_logu import Kurtarma, Tur
from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import LogSatiri, YerIstasyonu

KOPYALAR = (1, 2, 3)

# Kart programındaki değerler (guc_oylayici_task.hpp, uygulama.cpp, task_denetleyici.hpp).
TUR_MS = 500
ZAMAN_ASIMI_MS = 1500
IYILESME_KATI = 10

# Görev, zaman aşımının 10 katı sorunsuz çalışınca yeniden başlatma hakkı tazelenir (K-019). Beklenmeseydi
# üst üste denemeler hakkı bitirir ve kart resetlenirdi.
HAK_SURESI_S = ZAMAN_ASIMI_MS * IYILESME_KATI / 1000 + 1.0

HAZIRLIK_SURESI_S = 60.0  # Batarya boşsa NORMAL moda dönmesi beklenir.
DENEME_SURESI_S = 10.0
SAGLIKLI_TUR = 2  # Bu kadar uyumlu tur görülünce sistem düzelmiş sayılır.


@dataclass(frozen=True)
class HataTuru:
    ad: str
    komut: str
    basladi: str  # Enjektörün satırı; {kopya} yerine kopya numarası gelir.
    kurtarilir: bool  # Kopyanın yeniden başlatılması bekleniyor mu?


HATALAR = (
    HataTuru("girdi", "hata girdi", "Guc{kopya} girdisi bozuldu", kurtarilir=False),
    HataTuru("durum", "hata durum", "Guc{kopya} durumu bozuldu", kurtarilir=True),
    HataTuru("kilit", "hata kopya", "dongu basladi", kurtarilir=True),
)


@dataclass(frozen=True)
class Deneme:
    deneme: int
    hata: str
    kopya: int
    basarili: bool
    maskelendi: bool = False
    uyusmaz_tur: int = 0
    kurtarma_ms: int | None = None  # Hatanın başlangıcından kopyanın yeniden başlatılmasına kadar.
    uyum_ms: int | None = None  # Hatanın başlangıcından üç kopyanın yeniden aynı oyu vermesine kadar.
    aciklama: str = ""


@dataclass(frozen=True)
class OyKaydi:
    """G4'teki zaman çizelgesinin bir turu. goreli_ms: hatanın başlangıcına göre zaman."""

    deneme: int
    hata: str
    kopya: int
    goreli_ms: int
    oy1: str
    oy2: str
    oy3: str
    karar: str


class DenemeHatasi(Exception):
    """Beklenen olay gelmedi veya beklenmeyen bir şey oldu; deneme başarısız sayılır."""


@dataclass
class _Gozlem:
    """Bir denemede görülenler."""

    turlar: list[Tur] = field(default_factory=list)
    kurtarmalar: list[Kurtarma] = field(default_factory=list)
    baslangic_ms: int | None = None

    def hatadan_sonra(self) -> list[Tur]:
        return [tur for tur in self.turlar if self.baslangic_ms is not None and tur.zaman_ms >= self.baslangic_ms]


class GorevTmrDeneyi:
    def __init__(self, istasyon: YerIstasyonu, seed: int):
        self.oylar: list[OyKaydi] = []
        self._istasyon = istasyon
        self._rastgele = random.Random(seed)
        self._son_baslatma: dict[int, float] = {}
        self._gozlem = _Gozlem()

    def yurut(self, tur_sayisi: int) -> Iterator[Deneme]:
        """Her turda her hata türü her kopyada bir kez denenir."""
        sira = [(hata, kopya) for _ in range(tur_sayisi) for hata in HATALAR for kopya in KOPYALAR]
        for no, (hata, kopya) in enumerate(sira, start=1):
            yield self._dene(no, hata, kopya)

    def _dene(self, no: int, hata: HataTuru, kopya: int) -> Deneme:
        self._gozlem = _Gozlem()
        try:
            self._hazirla(hata, kopya)
            self._komut_ver(p.hata_enjekte_et(f"{hata.komut} {kopya}"))
            self._bitene_kadar_izle(hata, kopya)
            return self._degerlendir(no, hata, kopya)
        except DenemeHatasi as neden:
            return Deneme(no, hata.ad, kopya, basarili=False, aciklama=str(neden))
        finally:
            self._oylari_kaydet(no, hata, kopya)
            if hata.kurtarilir:
                self._son_baslatma[kopya] = self._istasyon.an()

    def _hazirla(self, hata: HataTuru, kopya: int) -> None:
        """NORMAL modda, uyumlu çalışan bir sistem bekler, sonra tura göre rastgele bir ana denk gelir."""
        if hata.kurtarilir and kopya in self._son_baslatma:
            self._oyala(self._son_baslatma[kopya] + HAK_SURESI_S - self._istasyon.an())
        # Mod GUVENLI olsaydı bozuk kopyanın GUVENLI oyu doğru oyla aynı olur, hata görünmezdi (K-029).
        self._komut_ver(p.gunese_al(True))
        self._komut_ver(p.mod_sinirla(p.GucModu.NORMAL))
        self._gozlem = _Gozlem()
        bitis = self._istasyon.an() + HAZIRLIK_SURESI_S
        while not self._saglikli_mi(self._gozlem.turlar):
            if not self._ilerle(bitis):
                raise DenemeHatasi("sistem NORMAL modda uyumlu çalışmıyor, deneme başlatılmadı")
        self._oyala(self._rastgele.uniform(0.0, TUR_MS / 1000))

    @staticmethod
    def _saglikli_mi(turlar: list[Tur]) -> bool:
        son = turlar[-SAGLIKLI_TUR:]
        return len(son) == SAGLIKLI_TUR and all(tur.karar == "NORMAL" and not tur.uyusmazlik for tur in son)

    def _bitene_kadar_izle(self, hata: HataTuru, kopya: int) -> None:
        basladi = re.compile(rf"\[enjektor\] {hata.basladi.format(kopya=kopya)}, zaman (\d+) ms")
        bitis = self._istasyon.an() + DENEME_SURESI_S
        while not self._bitti_mi(hata):
            if not self._ilerle(bitis, basladi):
                raise DenemeHatasi(self._eksik(hata))

    def _bitti_mi(self, hata: HataTuru) -> bool:
        """Hata görüldü, gerekiyorsa kopya kurtarıldı ve ardından uyumlu turlar geldi mi?"""
        sonra = self._gozlem.hatadan_sonra()
        if hata.kurtarilir:
            if not self._gozlem.kurtarmalar:
                return False
            kurtarma_ms = self._gozlem.kurtarmalar[-1].zaman_ms
            return self._saglikli_mi([tur for tur in sonra if tur.zaman_ms > kurtarma_ms])
        # Uyuşmazlık hiç görülmese de biter; değerlendirme bunu başarısız sayar.
        return len(sonra) > SAGLIKLI_TUR and self._saglikli_mi(sonra)

    def _eksik(self, hata: HataTuru) -> str:
        if self._gozlem.baslangic_ms is None:
            return "enjektörden hatanın başladığı bilgisi gelmedi"
        if hata.kurtarilir and not self._gozlem.kurtarmalar:
            return "bozuk kopya yeniden başlatılmadı"
        return "hatadan sonra kopyalar yeniden uyuşmadı"

    def _degerlendir(self, no: int, hata: HataTuru, kopya: int) -> Deneme:
        sonra = self._gozlem.hatadan_sonra()
        uyusmaz = [tur for tur in sonra if tur.uyusmazlik]
        maskelendi = bool(uyusmaz) and all(tur.karar == "NORMAL" and tur.cogunluk_var for tur in sonra)
        kurtarma = self._gozlem.kurtarmalar[0] if self._gozlem.kurtarmalar else None
        baslangic = self._gozlem.baslangic_ms
        sorun = self._sorunu_bul(hata, kopya, sonra, uyusmaz)
        return Deneme(
            no,
            hata.ad,
            kopya,
            basarili=maskelendi and not sorun,
            maskelendi=maskelendi,
            uyusmaz_tur=len(uyusmaz),
            kurtarma_ms=kurtarma.zaman_ms - baslangic if kurtarma else None,
            uyum_ms=self._uyum_ani(sonra) - baslangic,
            aciklama=sorun,
        )

    @staticmethod
    def _uyum_ani(turlar: list[Tur]) -> int:
        """Kesintisiz uyumun başladığı tur. Son turların uyumlu olduğu zaten bilinir."""
        an = turlar[-1].zaman_ms
        for tur in reversed(turlar):
            if tur.uyusmazlik:
                break
            an = tur.zaman_ms
        return an

    def _sorunu_bul(self, hata: HataTuru, kopya: int, sonra: list[Tur], uyusmaz: list[Tur]) -> str:
        numaralar = [tur.no for tur in self._gozlem.turlar]
        baskalari = {k.gorev for k in self._gozlem.kurtarmalar} - {f"Guc{kopya}"}
        if not uyusmaz:
            return "bozulan kopyanın oyu hiç farklı çıkmadı, hata görülmedi"
        if any(not tur.cogunluk_var for tur in sonra):
            return "çoğunluk kayboldu"
        if any(tur.karar != "NORMAL" for tur in sonra):
            return "karar değişti, hata maskelenmedi"
        if numaralar != list(range(numaralar[0], numaralar[0] + len(numaralar))):
            return "log'da eksik tur var, kararın hep doğru kaldığı söylenemez"
        if any(oy != "0" for tur in sonra for no, oy in enumerate(tur.oylar, start=1) if no != kopya):
            return "bozulmayan bir kopya da yanlış oy verdi"
        if baskalari:
            return f"suçsuz görev yeniden başlatıldı: {', '.join(sorted(baskalari))}"
        if not hata.kurtarilir and self._gozlem.kurtarmalar:
            return "bir turluk hata için kopya yeniden başlatıldı"
        if hata.kurtarilir and len(self._gozlem.kurtarmalar) != 1:
            return f"kopya {len(self._gozlem.kurtarmalar)} kez yeniden başlatıldı"
        if not hata.kurtarilir and len(uyusmaz) != 1:
            return f"bir turluk hata {len(uyusmaz)} tur sürdü"
        return ""

    def _ilerle(self, bitis: float, basladi: re.Pattern[str] | None = None) -> bool:
        """Bir olayı işler. Süre dolduysa False."""
        if (olay := self._istasyon.sonraki(bitis)) is None:
            return False
        if not isinstance(olay.icerik, LogSatiri):
            return olay.an < bitis
        metin = olay.icerik.metin
        if oylama_logu.MERHABA in metin:
            raise DenemeHatasi("kart resetlendi")
        if (tur := oylama_logu.turu_coz(metin)) is not None:
            self._gozlem.turlar.append(tur)
        elif (kurtarma := oylama_logu.kurtarmayi_coz(metin)) is not None:
            if not kurtarma.basarili:
                raise DenemeHatasi(f"{kurtarma.gorev} yeniden başlatılamadı")
            self._gozlem.kurtarmalar.append(kurtarma)
        elif basladi is not None and (eslesme := basladi.search(metin)):
            self._gozlem.baslangic_ms = int(eslesme[1])
        return olay.an < bitis

    def _oyala(self, sure_s: float) -> None:
        bitis = self._istasyon.an() + sure_s
        while sure_s > 0 and self._ilerle(bitis):
            pass

    def _komut_ver(self, komut: p.Komut) -> None:
        cevap = self._istasyon.komut_ver(komut)
        if cevap is None:
            raise DenemeHatasi(f"karttan cevap gelmedi: {komut.tur.name}")
        if cevap.sonuc != p.Sonuc.BASARILI:
            raise DenemeHatasi(f"kart komutu reddetti: {komut.tur.name}, {cevap.sonuc.name}")

    def _oylari_kaydet(self, no: int, hata: HataTuru, kopya: int) -> None:
        baslangic = self._gozlem.baslangic_ms
        if baslangic is not None:
            self.oylar += [
                OyKaydi(no, hata.ad, kopya, tur.zaman_ms - baslangic, *tur.oylar, tur.karar)
                for tur in self._gozlem.turlar
            ]
