"""D9: Yörünge senaryosu boyunca bellek hataları ve kilitlenmeler altında kartın ne kadar doğru çalıştığını sayar.

Kart her koşunun başında resetlenir: iki derleme de sayaçları sıfırken ve bataryası doluyken başlar.
"""

import random
import re
from collections.abc import Callable
from dataclasses import dataclass, field

from araclar.hata_enjeksiyonu.oylama_logu import kurtarmayi_coz
from araclar.senaryo.oynatici import Konum, Radyasyon, Sefi, SenaryoHatasi, SenaryoOynatici
from araclar.senaryo.yorunge import YORUNGE_S
from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import LogSatiri, Olay, YerIstasyonu

SEFI_ARALIGI = 4  # Kaç yörüngede bir (K-044).
SEFI_KOMUTLARI = ("hata dongu", "hata bloke", "hata kopya 1", "hata kopya 2", "hata kopya 3", "hata hardfault")
ACILIS_BEKLEME_S = 15.0

DURUM_PERIYODU_S = 1.0
EN_COK_ARALIK_S = 2.5  # Tek bir kayıp paket kesinti sayılmaz.

HAKEM = re.compile(
    r"\[hakem\] derleme (\d) (\d) (\d) (\d), ecc sdc (\d+), tmr sdc (\d+) maske (\d+) kayip (\d+), zaman (\d+) ms"
)
TARAMA = re.compile(r"\[tarama\] duzeltilen (\d+), kayip (\d+), zaman (\d+) ms")
BIT_HATASI = re.compile(r"\[(seu|mbu)\] (ecc|tmr) no (\d+),")
DIZI_BASI = re.compile(r"\[enjektor\] (seu|mbu) (ecc|tmr) oran \d+, seed ")


@dataclass(frozen=True)
class Derleme:
    tmr: int
    ecc: int
    watchdog: int
    optimize: int

    @property
    def ad(self) -> str:
        match (self.tmr, self.ecc, self.watchdog):
            case (1, 1, 1):
                return "korumali"
            case (0, 0, 0):
                return "korumasiz"
        raise SenaryoHatasi("kartta korumaların yalnızca bir kısmı açık")


@dataclass(frozen=True)
class ZamanOrnegi:
    """Sistem hatalarının o ana kadarki toplamı. Yalnızca değişince yazılır."""

    zaman_s: float
    ecc_sdc: int
    tmr_sdc: int
    reset: int


@dataclass(frozen=True)
class Ozet:
    sure_s: float
    enjeksiyon: int
    sefi: int
    ecc_duzeltilen: int
    ecc_yeniden_yazilan: int
    tmr_maskelenen: int
    tmr_kayip: int
    gorev_kurtarma: int
    reset: int
    ecc_sdc: int
    tmr_sdc: int
    kesinti_s: float
    en_uzun_kesinti_s: float
    alinan_paket: int
    kayip_paket: int
    en_cok_gecikme_ms: int


@dataclass
class ArtanSayac:
    """Kart resetlenince sıfırdan başlayan sayaçların bütün açılışlardaki toplamı."""

    onceki: tuple[int, ...]
    _taban: tuple[int, ...] = ()
    _son_zaman: int = -1

    def guncelle(self, zaman_ms: int, degerler: tuple[int, ...]) -> None:
        if zaman_ms < self._son_zaman:
            self._taban = self.toplam
        self.onceki, self._son_zaman = degerler, zaman_ms

    @property
    def toplam(self) -> tuple[int, ...]:
        taban = self._taban or (0,) * len(self.onceki)
        return tuple(a + b for a, b in zip(taban, self.onceki, strict=True))


@dataclass
class Dizi:
    """Bir hata dizisinin log'daki sıra numaralarından toplam hata sayısı; kaybolan log satırı sayıyı bozmaz."""

    biten: int = 0
    son: int = 0

    def hata(self, no: int) -> None:
        if no < self.son:
            self.yeniden_basla()
        self.son = no

    def yeniden_basla(self) -> None:
        self.biten += self.son
        self.son = 0


def sefi_plani(seed: int, yorunge_sayisi: int) -> list[Sefi]:
    """Türler karıştırılır ama eşit sayıda gelir. Yörüngenin son saniyeleri boş kalır, kurtarma aynı yörüngede biter."""
    uretec = random.Random(seed)
    plan: list[Sefi] = []
    kalan: list[str] = []
    for yorunge in range(SEFI_ARALIGI // 2, yorunge_sayisi + 1, SEFI_ARALIGI):
        if not kalan:
            kalan = uretec.sample(SEFI_KOMUTLARI, len(SEFI_KOMUTLARI))
        plan.append(Sefi(yorunge, round(uretec.uniform(5.0, YORUNGE_S - 10.0), 2), kalan.pop()))
    return plan


@dataclass
class _Kesinti:
    """Uydunun yer istasyonuna durum bildirmediği süre."""

    son: float = 0.0
    toplam: float = 0.0
    en_uzun: float = 0.0

    def durum_geldi(self, zaman: float) -> None:
        aralik = zaman - self.son
        if aralik > EN_COK_ARALIK_S:
            self.toplam += aralik - DURUM_PERIYODU_S
            self.en_uzun = max(self.en_uzun, aralik - DURUM_PERIYODU_S)
        self.son = max(self.son, zaman)


@dataclass
class _Sayaclar:
    hakem: ArtanSayac = field(default_factory=lambda: ArtanSayac((0, 0, 0, 0)))
    tarama: ArtanSayac = field(default_factory=lambda: ArtanSayac((0, 0)))
    diziler: dict[tuple[str, str], Dizi] = field(default_factory=dict)
    kesinti: _Kesinti = field(default_factory=_Kesinti)
    kurtarma: int = 0
    reset: int = 0
    paket: int = 0


class Kampanya:
    def __init__(
        self, istasyon: YerIstasyonu, seed: int, yorunge_sayisi: int, bildir: Callable[[str], None] = lambda _: None
    ):
        self.zaman: list[ZamanOrnegi] = [ZamanOrnegi(0.0, 0, 0, 0)]
        self.derleme: Derleme | None = None
        self._istasyon = istasyon
        self._yorunge_sayisi = yorunge_sayisi
        self._sayac = _Sayaclar()
        self._sure = 0.0
        self._donem = 0
        self._ilk_kayip = 0
        self._oynatici = SenaryoOynatici(
            istasyon,
            self._isle,
            Radyasyon(seed),
            resete_dayan=True,
            bildir=lambda metin: bildir(f"{metin}, {self._ilerleme()}"),
            sefiler=sefi_plani(seed, yorunge_sayisi),
        )

    def yurut(self) -> None:
        """Yarıda kesilirse o ana kadarki sonuç ozet() ve zaman ile yine alınabilir."""
        self.derleme = self._karti_resetle()
        self._donem = self._istasyon.donem
        self._ilk_kayip = self._istasyon.kayip_paket
        self._oynatici.oynat(self._yorunge_sayisi)

    def ozet(self) -> Ozet:
        s = self._sayac
        s.kesinti.durum_geldi(self._sure)  # Koşu bir kesintinin ortasında bittiyse o da sayılsın.
        ecc_sdc, tmr_sdc, maske, tmr_kayip = s.hakem.toplam
        duzeltilen, yeniden_yazilan = s.tarama.toplam
        adimlar = self._oynatici.adimlar
        return Ozet(
            sure_s=round(self._sure, 1),
            enjeksiyon=sum(dizi.biten + dizi.son for dizi in s.diziler.values()),
            sefi=sum(adim.olay == "SEFI" for adim in adimlar),
            ecc_duzeltilen=duzeltilen,
            ecc_yeniden_yazilan=yeniden_yazilan,
            tmr_maskelenen=maske,
            tmr_kayip=tmr_kayip,
            gorev_kurtarma=s.kurtarma,
            reset=s.reset,
            ecc_sdc=ecc_sdc,
            tmr_sdc=tmr_sdc,
            kesinti_s=round(s.kesinti.toplam, 1),
            en_uzun_kesinti_s=round(s.kesinti.en_uzun, 1),
            alinan_paket=s.paket,
            kayip_paket=self._istasyon.kayip_paket - self._ilk_kayip,
            en_cok_gecikme_ms=max((adim.gecikme_ms for adim in adimlar), default=0),
        )

    def zaman_cizelgesi(self) -> list[ZamanOrnegi]:
        """Son örnek koşunun bittiği andır; grafikteki çizgi oraya kadar uzar."""
        son = self.zaman[-1]
        return [*self.zaman, ZamanOrnegi(round(self._sure, 1), son.ecc_sdc, son.tmr_sdc, son.reset)]

    def _karti_resetle(self) -> Derleme:
        if self._istasyon.komut_ver(p.durum_iste()) is None:
            raise SenaryoHatasi("kart cevap vermiyor")
        eski_donem = self._istasyon.donem
        self._istasyon.komut_ver(p.hata_enjekte_et("hata hardfault"))
        bitis = self._istasyon.an() + ACILIS_BEKLEME_S
        while (olay := self._istasyon.sonraki(bitis)) is not None and olay.an < bitis:
            # Eski açılışın son satırı sırada bekliyor olabilir; yeni dönemin ilk paketinden sonrası okunur.
            if self._istasyon.donem == eski_donem or not isinstance(olay.icerik, LogSatiri):
                continue
            if m := HAKEM.search(olay.icerik.metin):
                derleme = Derleme(*map(int, m.groups()[:4]))
                _ = derleme.ad  # Karışık derleme bir saat sonra değil, şimdi reddedilsin.
                return derleme
        raise SenaryoHatasi("kart resetten sonra hakem satırı yazmadı; hata enjeksiyonlu program yüklü mü?")

    def _isle(self, konum: Konum, olay: Olay) -> None:
        zaman = max(konum.senaryo_s, 0.0)
        self._sure = max(self._sure, zaman)
        if isinstance(olay.icerik, LogSatiri):
            self._logu_isle(olay.icerik.metin)
        elif isinstance(olay.icerik, p.Durum | p.FaydaliYukOlcumu | p.Cevap):
            self._sayac.paket += 1
            if isinstance(olay.icerik, p.Durum):
                self._sayac.kesinti.durum_geldi(zaman)
        if self._istasyon.donem != self._donem:
            self._sayac.reset += self._istasyon.donem - self._donem
            self._donem = self._istasyon.donem
        self._zamani_yaz(zaman)

    def _logu_isle(self, metin: str) -> None:
        s = self._sayac
        if m := BIT_HATASI.search(metin):
            s.diziler.setdefault((m[1], m[2]), Dizi()).hata(int(m[3]))
        elif m := DIZI_BASI.search(metin):
            s.diziler.setdefault((m[1], m[2]), Dizi()).yeniden_basla()
        elif m := HAKEM.search(metin):
            *_, ecc_sdc, tmr_sdc, maske, kayip, zaman_ms = map(int, m.groups())
            s.hakem.guncelle(zaman_ms, (ecc_sdc, tmr_sdc, maske, kayip))
        elif m := TARAMA.search(metin):
            s.tarama.guncelle(int(m[3]), (int(m[1]), int(m[2])))
        elif (kurtarma := kurtarmayi_coz(metin)) and kurtarma.basarili:
            s.kurtarma += 1

    def _zamani_yaz(self, zaman: float) -> None:
        ecc_sdc, tmr_sdc, *_ = self._sayac.hakem.toplam
        son = self.zaman[-1]
        if (ecc_sdc, tmr_sdc, self._sayac.reset) != (son.ecc_sdc, son.tmr_sdc, son.reset):
            self.zaman.append(ZamanOrnegi(round(zaman, 1), ecc_sdc, tmr_sdc, self._sayac.reset))

    def _ilerleme(self) -> str:
        son = self.zaman[-1]
        return f"sessiz hata {son.ecc_sdc + son.tmr_sdc}, reset {son.reset}"
