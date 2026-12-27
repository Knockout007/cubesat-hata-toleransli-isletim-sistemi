"""Güvenlik sayfasının denemeleri: değiştirilmiş paket iki yönde de reddediliyor mu? Okuyucu thread'inde çalışır.

Ölçüm değildir; rapordaki sonuçlar D7'nin betiğinden gelir (araclar/senaryo/saldiri_deneyi.py).
"""

from collections.abc import Callable, Iterable
from dataclasses import dataclass
from enum import StrEnum

from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import Olay, YerIstasyonu
from araclar.yer_istasyonu.gorunum.aradaki_hat import AradakiHat


class Yon(StrEnum):
    KARTA = "Karta giden komut"
    YERE = "Karttan gelen telemetri"


class Karar(StrEnum):
    REDDEDILDI = "reddedildi"
    KABUL = "KABUL EDİLDİ"
    CEVAP_YOK = "yapılamadı, kart cevap vermiyor"
    PAKET_YOK = "yapılamadı, karttan henüz paket gelmedi"
    BELIRSIZ = "belirsiz, kartın sayaçları beklendiği gibi artmadı"


@dataclass(frozen=True)
class HatOzeti:
    """İstasyonun sayaçlarının bir andaki kopyası. İstasyonu yalnızca okuyucu thread'i kullanır."""

    son_sayac: int | None
    reddedilen: int
    kayip: int
    bozuk: int


class SaldiriDenemesi:
    def __init__(self, istasyon: YerIstasyonu, hat: AradakiHat, bildir: Callable[[Yon, Karar], None]):
        self._istasyon = istasyon
        self._hat = hat
        self._bildir = bildir
        self._yerde_once: int | None = None  # Sahte telemetri sokulmadan önceki ret sayısı.
        # Kartın sayaçlarını getiren iki durum isteğinin ve aradaki bozuk komutun sayaçları.
        self._istekler: tuple[int, int, int] | None = None
        self._son: p.Durum | None = None
        self._once: p.Durum | None = None

    def baslat(self, yon: Yon) -> None:
        if yon == Yon.KARTA:
            self._karta_saldir()
        elif self._hat.sahte_sok():
            self._yerde_once = self._istasyon.reddedilen_paket
        else:
            self._bildir(yon, Karar.PAKET_YOK)

    def _karta_saldir(self) -> None:
        """Bozuk komuttan önce ve sonra kartın ret sayacı istenir. Kart bozuk komuta cevap vermez (K-037)."""
        self._istekler = self._once = None
        if (once := self._istasyon.komut_ver(p.durum_iste())) is None:
            self._bildir(Yon.KARTA, Karar.CEVAP_YOK)
            return
        self._hat.gideni_boz()
        bozuk = self._istasyon.gonder(p.gunese_al(False))
        if (sonra := self._istasyon.komut_ver(p.durum_iste())) is None:
            self._bildir(Yon.KARTA, Karar.CEVAP_YOK)
            return
        self._istekler = (once.komut_sayaci, bozuk, sonra.komut_sayaci)

    def okumadan_sonra(self) -> None:
        """Sahte telemetri hatta girdiyse istasyon onu aynı okumada değerlendirmiştir; sonucu bildirir."""
        if self._yerde_once is None or self._hat.sahte_bekliyor:
            return
        reddedildi = self._istasyon.reddedilen_paket > self._yerde_once
        self._yerde_once = None
        self._bildir(Yon.YERE, Karar.REDDEDILDI if reddedildi else Karar.KABUL)

    def izle(self, olaylar: Iterable[Olay]) -> None:
        """Bütün olaylar sırasıyla verilir. Kart önce DURUM'u, sonra cevabı gönderir."""
        for olay in olaylar:
            if isinstance(olay.icerik, p.Durum):
                self._son = olay.icerik
            elif isinstance(olay.icerik, p.Cevap) and self._istekler:
                self._cevabi_degerlendir(olay.icerik.komut_sayaci)

    def _cevabi_degerlendir(self, sayac: int) -> None:
        once, bozuk, sonra = self._istekler
        if sayac == once:
            self._once = self._son
        elif sayac == bozuk:
            self._bitir(Karar.KABUL)
        elif sayac == sonra:
            self._bitir(self._sayaclara_bak())

    def _sayaclara_bak(self) -> Karar:
        if self._once is None or self._son is None:
            return Karar.BELIRSIZ
        ret = self._son.reddedilen_paket - self._once.reddedilen_paket
        bozuk = self._son.bozuk_cerceve - self._once.bozuk_cerceve
        # Karta hiç ulaşmayan veya hatta bozulan paket reddedilmiş sayılmaz (K-038).
        return Karar.REDDEDILDI if (ret, bozuk) == (1, 0) else Karar.BELIRSIZ

    def _bitir(self, karar: Karar) -> None:
        self._istekler = None
        self._bildir(Yon.KARTA, karar)
