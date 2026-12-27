"""Yer istasyonu arayüzü.

Proje kökünden: python -m araclar.yer_istasyonu.gorunum [--port COM5]
Portu aynı anda tek program açabilir; konsol veya seri terminal açık olmamalıdır.
"""

import argparse
import sys

from araclar.yer_istasyonu.cekirdek import anahtar, seri_hat
from araclar.yer_istasyonu.gorunum.uygulama import calistir


def main() -> int:
    secenekler = argparse.ArgumentParser(description="Yer istasyonu arayüzü")
    secenekler.add_argument("--port", help="ör. COM5; verilmezse ST-LINK portu aranır")
    secim = secenekler.parse_args()
    try:
        ortak_anahtar = anahtar.oku()
        hat = seri_hat.ac(secim.port)
    except (OSError, RuntimeError) as neden:  # Anahtar yok, kart takılı değil veya portu başka program kullanıyor.
        print(f"HATA: {neden}")
        return 1
    return calistir(hat, ortak_anahtar, secim.port or "ST-LINK")


if __name__ == "__main__":
    sys.exit(main())
