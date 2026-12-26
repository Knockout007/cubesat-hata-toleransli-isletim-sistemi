"""Uydu ile yer istasyonunun ortak anahtarını üretir. Bir kez çalıştırılır.

Proje kökünden: python -m araclar.yer_istasyonu.anahtar_uret
"""

import sys

from araclar.yer_istasyonu.cekirdek import anahtar


def main() -> int:
    sys.stdout.reconfigure(errors="replace")
    try:
        anahtar.uret()
    except FileExistsError:
        print(f"{anahtar.VARSAYILAN_YOL} zaten var, değiştirilmedi. Yeni anahtar için önce dosyayı sil.")
        return 1
    print(f"Anahtar yazıldı: {anahtar.VARSAYILAN_YOL}\nBu dosyayı paylaşma. Kart programını yeniden derleyip yükle.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
