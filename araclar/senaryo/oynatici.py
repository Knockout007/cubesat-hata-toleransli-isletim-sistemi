"""Yörünge senaryosunu karta oynatır: güneş/gölge, SAA'da artan bellek hataları ve yer istasyonu penceresi.

Tek başına denemek için, proje kökünden: python -m araclar.senaryo.oynatici [--yorunge 1]
"""

import argparse
import sys
from collections.abc import Callable, Sequence
from functools import partial
from dataclasses import dataclass

from araclar.hata_enjeksiyonu.oylama_logu import MERHABA
from araclar.senaryo.yorunge import GOLGE, PENCERE, SAA, YORUNGE_S
from araclar.yer_istasyonu.cekirdek import anahtar, seri_hat
from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import LogSatiri, Olay, YerIstasyonu

VARSAYILAN_SEED = 20261227
EN_COK_ORAN = 1200  # Kart programındaki sınır (bit_hatasi_ureteci.hpp).
EN_COK_GECIKME_MS = 500

# Bir seed'in yörüngeleri ve yeniden başlatmaları birbirinin dizisini kullanmasın.
YORUNGE_SEED_ADIMI = 1000


class SenaryoHatasi(Exception):
    """Senaryo sürdürülemedi: kart cevap vermiyor veya resetlendi."""


@dataclass(frozen=True)
class Akis:
    """Tek türden bellek hatalarının dizisi (K-040). oran, SAA dışında dakikadaki ortalama hatadır."""

    tur: str
    bolge: str
    oran: int


@dataclass(frozen=True)
class Radyasyon:
    """Yörünge boyunca enjekte edilecek bellek hataları."""

    seed: int
    akislar: tuple[Akis, ...] = (
        Akis("seu", "ecc", 24),
        Akis("mbu", "ecc", 1),
        Akis("seu", "tmr", 12),
        Akis("mbu", "tmr", 1),
    )
    saa_kati: int = 10

    def __post_init__(self):
        if any(akis.oran * self.saa_kati > EN_COK_ORAN for akis in self.akislar):
            raise ValueError(f"SAA'daki oran dakikada {EN_COK_ORAN} hatayı aşıyor")

    def baslat(self, dizi: int, saada: bool) -> list[str]:
        """Dizileri baştan başlatan komutlar. Aynı dizi numarası hep aynı hataları verir."""
        return [f"{komut} {self.seed + dizi}" for komut in self.oranla(saada)]

    def oranla(self, saada: bool) -> list[str]:
        """Süren dizilerin yalnızca hızını değiştiren komutlar."""
        kat = self.saa_kati if saada else 1
        return [f"{akis.tur} {akis.bolge} {akis.oran * kat}" for akis in self.akislar]

    def durdur(self) -> list[str]:
        return [f"{akis.tur} {akis.bolge} 0" for akis in self.akislar]


@dataclass(frozen=True)
class Sefi:
    """Bir görevi kilitleyen veya işlemciyi durduran hata. saniye, yörüngenin başından itibarendir."""

    yorunge: int
    saniye: float
    komut: str


@dataclass(frozen=True)
class Konum:
    """Bir olayın yörüngedeki yeri. saniye, yörüngenin başından itibarendir."""

    yorunge: int
    saniye: float

    @property
    def senaryo_s(self) -> float:
        """Senaryonun başından itibaren geçen süre."""
        return (self.yorunge - 1) * YORUNGE_S + self.saniye


@dataclass(frozen=True)
class Adim:
    """Karta gönderilen bir senaryo komutu."""

    yorunge: int
    olay: str
    komut: str
    planlanan_s: float  # Senaryonun başından itibaren.
    gecikme_ms: int
    kabul: bool


class SenaryoOynatici:
    """Komutları zamanında gönderir, arada gelen olayları `isle` fonksiyonuna verir.

    resete_dayan: kart resetlenirse güneş ve radyasyon durumu yeniden verilir. False ise reset ve cevapsız komut
    SenaryoHatasi'dır.
    """

    def __init__(
        self,
        istasyon: YerIstasyonu,
        isle: Callable[[Konum, Olay], None],
        radyasyon: Radyasyon | None = None,
        resete_dayan: bool = False,
        bildir: Callable[[str], None] = lambda _: None,
        sefiler: Sequence[Sefi] = (),
    ):
        self.adimlar: list[Adim] = []
        self._istasyon = istasyon
        self._isle = isle
        self._radyasyon = radyasyon
        self._resete_dayan = resete_dayan
        self._bildir = bildir
        self._sefiler = sefiler
        self._baslangic = 0.0
        self._yorunge = 1
        self._yineleme = 0  # Bu yörüngede kartın kabul ettiği dizi başlatmaları.
        self._guneste = True
        self._saada = False
        # Kart son komutu duymadı, büyük olasılıkla resetleniyor. Yeni komut gönderilmez; ilk durum paketinde
        # hepsi birden yenilenir.
        self._yenilenecek = False
        self._donem: int | None = None  # Durumun bütünüyle verildiği açılış. Kart resetlenince değişir.

    def oynat(self, yorunge_sayisi: int) -> None:
        # İlk komut telemetriyi bekler (K-037); bu bekleme senaryonun süresinden yemesin.
        if self._istasyon.komut_ver(p.durum_iste()) is None:
            raise SenaryoHatasi("kart cevap vermiyor")
        # Zamanlar hep buradan hesaplanır; komutların küçük gecikmeleri birikmez.
        self._baslangic = self._istasyon.an()
        olaylar = (
            (GOLGE.bas, self._golgeye_gir),
            (GOLGE.son, self._gunese_cik),
            (SAA.bas, self._saaya_gir),
            (SAA.son, self._saadan_cik),
            (PENCERE.bas, self._pencereyi_ac),
        )
        for self._yorunge in range(1, yorunge_sayisi + 1):
            self._bildir(f"yörünge {self._yorunge}/{yorunge_sayisi}")
            yorunge_basi = (self._yorunge - 1) * YORUNGE_S
            sefiler = [(s.saniye, partial(self._sefi_ver, s)) for s in self._sefiler if s.yorunge == self._yorunge]
            for an, uygula in sorted((*olaylar, *sefiler), key=lambda olay: olay[0]):
                self._bekle(yorunge_basi + an)
                uygula(yorunge_basi + an)
            self._bekle(yorunge_basi + YORUNGE_S)
        if self._radyasyon:
            self._enjekte_et("bitiş", yorunge_sayisi * YORUNGE_S, self._radyasyon.durdur())

    def _golgeye_gir(self, planlanan: float) -> None:
        self._guneste = False
        self._yineleme = 0
        if not self._yenilenecek:
            self._butun_durumu_ver("gölge", planlanan)

    def _butun_durumu_ver(self, olay: str, planlanan: float) -> None:
        komut, metin = p.gunese_al(self._guneste), "gunes" if self._guneste else "golge"
        if not self._ver(olay, planlanan, komut, metin):
            return
        self._donem = self._istasyon.donem
        if self._radyasyon:
            # Dizi her yörüngede baştan kurulur: bir reset yalnızca o yörüngenin hatalarını değiştirir, sonraki
            # yörüngede korumalı ve korumasız kart yine aynı hataları alır.
            dizi = self._yorunge * YORUNGE_SEED_ADIMI + self._yineleme
            # Kart duymadıysa numara harcanmaz; yörünge yenilemede yine ilk dizisiyle başlar.
            self._yineleme += self._enjekte_et(olay, planlanan, self._radyasyon.baslat(dizi, self._saada))

    def _gunese_cik(self, planlanan: float) -> None:
        self._guneste = True
        if not self._yenilenecek:
            self._ver("güneş", planlanan, p.gunese_al(True), "gunes")

    def _saaya_gir(self, planlanan: float) -> None:
        self._saa_degisti("SAA girişi", planlanan, True)

    def _saadan_cik(self, planlanan: float) -> None:
        self._saa_degisti("SAA çıkışı", planlanan, False)

    def _saa_degisti(self, olay: str, planlanan: float, saada: bool) -> None:
        self._saada = saada
        if self._radyasyon and not self._yenilenecek:
            self._enjekte_et(olay, planlanan, self._radyasyon.oranla(saada))

    def _pencereyi_ac(self, planlanan: float) -> None:
        if not self._yenilenecek:
            self._ver("görüş", planlanan, p.durum_iste(), "durum")

    def _sefi_ver(self, sefi: Sefi, planlanan: float) -> None:
        # Cevap beklenir ama gelmemesi hata sayılmaz: kart bu komutla kilitlenebilir veya resetlenebilir.
        if not self._yenilenecek:
            self._gonder("SEFI", planlanan, p.hata_enjekte_et(sefi.komut), sefi.komut)

    def _bekle(self, an: float) -> None:
        bitis = self._baslangic + an
        while self._istasyon.an() < bitis:
            if (olay := self._istasyon.sonraki(bitis)) is not None:
                self._olayi_isle(olay)

    def _olayi_isle(self, olay: Olay) -> None:
        saniye = olay.an - self._baslangic - (self._yorunge - 1) * YORUNGE_S
        self._isle(Konum(self._yorunge, saniye), olay)
        if isinstance(olay.icerik, LogSatiri) and MERHABA in olay.icerik.metin and not self._resete_dayan:
            raise SenaryoHatasi("kart senaryonun ortasında resetlendi")
        # Resetlenen kart güneş ve radyasyon durumunu unutur.
        if isinstance(olay.icerik, p.Durum) and (self._yenilenecek or self._istasyon.donem != self._donem):
            self._yenilenecek = False
            self._butun_durumu_ver("yenileme", self._istasyon.an() - self._baslangic)

    def _enjekte_et(self, olay: str, planlanan: float, komutlar: list[str]) -> bool:
        """Kart bir komutu duymazsa kalanlar gönderilmez, yenilemede verilir. Dönüş: ilki kabul edildi mi."""
        kabuller = 0
        for metin in komutlar:
            if not self._ver(olay, planlanan, p.hata_enjekte_et(metin), metin):
                break
            kabuller += 1
        return kabuller > 0

    def _ver(self, olay: str, planlanan: float, komut: p.Komut, metin: str) -> bool:
        cevap = self._gonder(olay, planlanan, komut, metin)
        kabul = cevap == p.Sonuc.BASARILI
        if not kabul:
            if not self._resete_dayan:
                raise SenaryoHatasi(f"komut uygulanmadı: {metin}, {cevap.name if cevap else 'cevap yok'}")
            self._yenilenecek = True
        return kabul

    def _gonder(self, olay: str, planlanan: float, komut: p.Komut, metin: str) -> p.Sonuc | None:
        gecikme_ms = round((self._istasyon.an() - self._baslangic - planlanan) * 1000)
        cevap = self._istasyon.komut_ver(komut)
        sonuc = cevap.sonuc if cevap else None
        kabul = sonuc == p.Sonuc.BASARILI
        self.adimlar.append(Adim(self._yorunge, olay, metin, round(planlanan, 3), gecikme_ms, kabul))
        return sonuc


def main() -> int:
    secenekler = argparse.ArgumentParser(description="Yörünge senaryosunu karta oynatır")
    secenekler.add_argument("--yorunge", type=int, default=1, help="90 saniyelik yörünge sayısı")
    secenekler.add_argument("--port", help="ör. COM5; verilmezse ST-LINK portu aranır")
    secenekler.add_argument("--seed", type=int, default=VARSAYILAN_SEED)
    girdi = secenekler.parse_args()
    if girdi.yorunge < 1:
        secenekler.error("--yorunge en az 1 olmalı")

    ortak_anahtar = anahtar.oku()
    hat = seri_hat.ac(girdi.port)
    hatalar = 0

    def say(_: Konum, olay: Olay) -> None:
        nonlocal hatalar
        hatalar += isinstance(olay.icerik, LogSatiri) and olay.icerik.metin.startswith(("[seu]", "[mbu]"))

    oynatici = SenaryoOynatici(
        YerIstasyonu(hat, ortak_anahtar), say, Radyasyon(girdi.seed), bildir=lambda metin: print(metin, flush=True)
    )
    try:
        oynatici.oynat(girdi.yorunge)
    except SenaryoHatasi as neden:
        print(f"yarıda kaldı: {neden}\nKALDI")
        return 1
    finally:
        hat.close()
        for adim in oynatici.adimlar:
            print(f"{adim.planlanan_s:>7.1f} s  +{adim.gecikme_ms:>3} ms  {adim.olay:<11} {adim.komut}")
    en_gec = max(adim.gecikme_ms for adim in oynatici.adimlar)
    print(f"{len(oynatici.adimlar)} komut, en büyük gecikme {en_gec} ms, kartın yazdığı bellek hatası {hatalar}")
    gecti = en_gec <= EN_COK_GECIKME_MS and hatalar > 0
    print("GEÇTİ" if gecti else "KALDI")
    return 0 if gecti else 1


if __name__ == "__main__":
    sys.exit(main())
