"""Arayüzü kart olmadan, sahte uyduyla açar. Proje kökünden: python -m testler.yer_istasyonu.sahte_arayuz

Sahte uydu 90 saniyelik yörüngede kendiliğinden gölgeye girip çıkar. Değerler uydurmadır, rapora girmez.
"""

import math
import sys
import time

from araclar.yer_istasyonu.gorunum.uygulama import calistir
from testler.analiz.sahte_uydu import ANAHTAR, SahteUydu


class GercekZamanliUydu(SahteUydu):
    """Sanal saati gerçek saate uydurur; yoksa yörüngeler göz açıp kapayana kadar geçerdi."""

    def __init__(self):
        super().__init__(akim_ua=(6300, 5600, 5900), kendi_yorungesi=True, sicaklik_c=_sicaklik)
        self._bas = time.monotonic()

    def read(self, size: int) -> bytes:
        if not self.in_waiting:
            time.sleep(max(0.0, self._bas + self.saat() + self.BEKLEME_S - time.monotonic()))
        return super().read(size)


def _sicaklik(saniye: float) -> float:
    return 24.5 + 1.5 * math.sin(saniye / 15)


if __name__ == "__main__":
    sys.exit(calistir(GercekZamanliUydu(), ANAHTAR, "sahte uydu"))
