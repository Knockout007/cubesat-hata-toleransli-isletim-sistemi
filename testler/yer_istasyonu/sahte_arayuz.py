"""Arayüzü kart olmadan, sahte uyduyla açar. Proje kökünden: python -m testler.yer_istasyonu.sahte_arayuz

Sahte uydu 90 saniyelik yörüngede kendiliğinden gölgeye girip çıkar ve PLAN'daki hataları alır. Değerler uydurmadır, rapora girmez.
"""

import math
import sys
import time

from araclar.yer_istasyonu.gorunum.uygulama import calistir
from araclar.yer_istasyonu.cekirdek.paket import Paket, PaketTuru
from testler.analiz.sahte_uydu import ANAHTAR, SahteUydu


# İlk yörüngenin saniyesi ve o anda alınan hata.
PLAN = (
    (3, "seu ecc 24 1"),
    (3, "seu tmr 12 1"),
    (12, "hata durum 1"),
    (24, "hata kopya 2"),
    (48, "seu ecc 240"),  # SAA geçişi: hatalar on katına çıkar.
    (60, "seu ecc 24"),
    (75, "hata hardfault"),
)


class GercekZamanliUydu(SahteUydu):
    """Sanal saati gerçek saate uydurur; yoksa yörüngeler göz açıp kapayana kadar geçerdi."""

    def __init__(self):
        super().__init__(akim_ua=(6300, 5600, 5900), kendi_yorungesi=True, sicaklik_c=_sicaklik, derleme="1 1 1 1")
        self._plan = list(PLAN)
        self._bas = time.monotonic()

    def read(self, size: int) -> bytes:
        if not self.in_waiting:
            time.sleep(max(0.0, self._bas + self.saat() + self.BEKLEME_S - time.monotonic()))
        while self._plan and self._plan[0][0] <= self.saat():
            self._uygula(Paket(PaketTuru.HATA_ENJEKTE_ET, 0, self._plan.pop(0)[1].encode()))
        return super().read(size)


def _sicaklik(saniye: float) -> float:
    return 24.5 + 1.5 * math.sin(saniye / 15)


if __name__ == "__main__":
    sys.exit(calistir(GercekZamanliUydu(), ANAHTAR, "sahte uydu"))
