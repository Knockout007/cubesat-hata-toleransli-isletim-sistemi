"""D8 (sade hali): güneş ve gölgeyi sırayla oynatır, güç modunun eşiklere göre değiştiğini denetler.

Bellek hatası enjekte edilmez; SAA geçişi ve yer istasyonu penceresi yalnızca kayda işlenir. Hatalarla birlikte
çalışma D9'da denenir.
"""

from collections.abc import Callable
from dataclasses import dataclass
from itertools import pairwise

from araclar.hata_enjeksiyonu import oylama_logu
from araclar.hata_enjeksiyonu.oylama_logu import Tur
from araclar.senaryo.oynatici import Konum, SenaryoHatasi, SenaryoOynatici
from araclar.senaryo.yorunge import PENCERE, SAA
from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import LogSatiri, Olay, YerIstasyonu

HAZIRLIK_SURESI_S = 180.0
DOLU_BINDE = 1000

# Kart programındaki değerler (guc_modu.hpp, batarya_modeli.hpp, guc_oylayici_task.hpp).
DUSUK_GUCE_GIRIS, DUSUK_GUCTEN_CIKIS = 400, 500
GUVENLIYE_GIRIS, GUVENLIDEN_CIKIS = 200, 300
KAPASITE_UJ = 1_800_000
PANEL_UW = 100_000
TUR_MS = 500

# Durum paketi bir turun ortasında hazırlanmış olabilir: doluluk yeni, mod bir önceki turun. Bir turda doluluk en
# çok bu kadar değişir (yüksüz panel).
TOLERANS_BINDE = -(-PANEL_UW * TUR_MS // KAPASITE_UJ)

# Bundan büyük akım yükün açık olduğunu gösterir. INA3221'in adımı 0,4 mA'dir.
ACIK_AKIM_UA = 1000

# Moda göre dolulukta izin verilen aralık (histerezis yüzünden aralıklar örtüşür).
DOLULUK_ARALIGI = {
    p.GucModu.NORMAL: (DUSUK_GUCE_GIRIS, DOLU_BINDE),
    p.GucModu.DUSUK_GUC: (GUVENLIYE_GIRIS, DUSUK_GUCTEN_CIKIS),
    p.GucModu.GUVENLI: (0, GUVENLIDEN_CIKIS),
}

# Bir yörüngede beklenen geçişler. Daha fazlası titreme, daha azı denenmemiş eşik demektir.
BEKLENEN_GECISLER = ("DUSUK_GUC", "GUVENLI", "DUSUK_GUC", "NORMAL")

HAZIRLIK = Konum(0, 0.0)


@dataclass(frozen=True)
class Ornek:
    """Bir durum paketi. zaman_s ilk gölgenin başından itibarendir ve kartın saatiyle ölçülür."""

    yorunge: int
    zaman_s: float
    guneste: bool
    saa: bool
    pencere: bool
    doluluk_binde: int
    mod: str
    radyo_ua: int
    isitici_ua: int
    faydali_yuk_ua: int


@dataclass(frozen=True)
class Sonuc:
    ornekler: list[Ornek]
    gecisler: dict[int, list[str]]  # Yörünge numarasına göre, sırayla girilen modlar.
    sorunlar: list[str]


class YorungeDeneyi:
    def __init__(self, istasyon: YerIstasyonu, bildir: Callable[[str], None] = lambda _: None):
        self._istasyon = istasyon
        self._bildir = bildir
        self._durumlar: list[tuple[Konum, p.Durum]] = []
        self._turlar: list[tuple[int, Tur]] = []  # Yörünge numarasıyla; 0 hazırlıktır.

    def yurut(self, yorunge_sayisi: int) -> Sonuc:
        self._hazirla()
        SenaryoOynatici(self._istasyon, self._isle, bildir=self._bildir).oynat(yorunge_sayisi)
        return self._sonuc(yorunge_sayisi)

    def _hazirla(self) -> None:
        self._bildir("bataryanın dolması bekleniyor")
        for komut in (p.gunese_al(True), p.mod_sinirla(p.GucModu.NORMAL), p.faydali_yuku_ac(True)):
            self._komut_ver(komut)
        bitis = self._istasyon.an() + HAZIRLIK_SURESI_S
        while not self._dolu_mu():
            if self._istasyon.an() >= bitis:
                raise SenaryoHatasi("batarya dolmadı: yükler panelden çok güç çekiyor olabilir (K-028)")
            if (olay := self._istasyon.sonraki(bitis)) is not None:
                self._isle(HAZIRLIK, olay)

    def _dolu_mu(self) -> bool:
        if not self._durumlar:
            return False
        durum = self._durumlar[-1][1]
        return durum.doluluk_binde == DOLU_BINDE and durum.mod == p.GucModu.NORMAL and durum.faydali_yuk_acik

    def _isle(self, konum: Konum, olay: Olay) -> None:
        if isinstance(olay.icerik, p.Durum):
            self._durumlar.append((konum, olay.icerik))
        elif isinstance(olay.icerik, LogSatiri):
            if oylama_logu.MERHABA in olay.icerik.metin:
                raise SenaryoHatasi("kart senaryonun ortasında resetlendi")
            if (tur := oylama_logu.turu_coz(olay.icerik.metin)) is not None:
                self._turlar.append((konum.yorunge, tur))

    def _komut_ver(self, komut: p.Komut) -> None:
        cevap = self._istasyon.komut_ver(komut)
        if cevap is None or cevap.sonuc != p.Sonuc.BASARILI:
            raise SenaryoHatasi(f"komut uygulanmadı: {komut.tur.name}, {cevap.sonuc.name if cevap else 'cevap yok'}")

    def _sonuc(self, yorunge_sayisi: int) -> Sonuc:
        durumlar = [(konum, durum) for konum, durum in self._durumlar if konum.yorunge > 0]
        if not durumlar:
            raise SenaryoHatasi("karttan hiç durum paketi gelmedi")
        ilk_ms = durumlar[0][1].zaman_ms
        ornekler = [
            Ornek(
                konum.yorunge,
                (durum.zaman_ms - ilk_ms) / 1000,
                durum.guneste,
                SAA.icinde(konum.saniye),
                PENCERE.icinde(konum.saniye),
                durum.doluluk_binde,
                durum.mod.name,
                *(kanal.akim_ua for kanal in durum.kanallar),
            )
            for konum, durum in durumlar
        ]
        gecisler = self._gecisleri_bul(yorunge_sayisi)
        sorunlar = [
            *self._gecisleri_denetle(gecisler),
            *self._turlari_denetle(),
            *(sorun for _, durum in durumlar if (sorun := dolulugu_denetle(durum))),
            *(sorun for (_, once), (_, durum) in pairwise(durumlar) if (sorun := yukleri_denetle(once, durum))),
        ]
        return Sonuc(ornekler, gecisler, sorunlar)

    def _gecisleri_bul(self, yorunge_sayisi: int) -> dict[int, list[str]]:
        """Paketler saniyede bir gelir; araya sığan bir titreme görülsün diye her turun kararına bakılır."""
        gecisler: dict[int, list[str]] = {yorunge: [] for yorunge in range(1, yorunge_sayisi + 1)}
        for (_, once), (yorunge, tur) in pairwise(self._turlar):
            if yorunge > 0 and tur.karar != once.karar:
                gecisler[yorunge].append(tur.karar)
        return gecisler

    @staticmethod
    def _gecisleri_denetle(gecisler: dict[int, list[str]]) -> list[str]:
        return [
            f"yörünge {yorunge}: beklenen geçişler {' > '.join(BEKLENEN_GECISLER)},"
            f" görülen {' > '.join(gorulen) or 'yok'}"
            for yorunge, gorulen in gecisler.items()
            if tuple(gorulen) != BEKLENEN_GECISLER
        ]

    def _turlari_denetle(self) -> list[str]:
        turlar = [tur for yorunge, tur in self._turlar if yorunge > 0]
        if not turlar:
            return ["log'da oylama satırı yok"]
        eksik = sum(tur.no - once.no - 1 for once, tur in pairwise(turlar))
        return [f"log'da {eksik} tur eksik, aradaki bir titreme görülmemiş olabilir"] if eksik else []


def dolulugu_denetle(durum: p.Durum) -> str:
    """Mod, bataryanın doluluğuna uygun mu? Uygunsa boş metin."""
    alt, ust = DOLULUK_ARALIGI[durum.mod]
    if alt - TOLERANS_BINDE <= durum.doluluk_binde <= ust + TOLERANS_BINDE:
        return ""
    return f"{durum.zaman_ms} ms: doluluk binde {durum.doluluk_binde} iken mod {durum.mod.name}"


def yukleri_denetle(once: p.Durum, durum: p.Durum) -> str:
    """Ölçülen akımlar moda uyuyor mu? Uyuyorsa boş metin."""
    if durum.olcum_sonucu != p.Sonuc.BASARILI:
        return f"{durum.zaman_ms} ms: akım ölçülemedi, {durum.olcum_sonucu.name}"
    if durum.mod != once.mod:
        return ""  # Akım, yeni mod uygulanmadan önce ölçülmüş olabilir.
    acik = tuple(kanal.akim_ua > ACIK_AKIM_UA for kanal in durum.kanallar)
    beklenen = (True, durum.mod == p.GucModu.NORMAL, durum.mod != p.GucModu.GUVENLI)
    if acik == beklenen:
        return ""
    adlar = ("radyo", "ısıtıcı", "faydalı yük")
    yanlis = [
        f"{ad} {'açık' if a else 'kapalı'}" for ad, a, b in zip(adlar, acik, beklenen, strict=True) if a != b
    ]
    return f"{durum.zaman_ms} ms: {durum.mod.name} modunda {', '.join(yanlis)}"
