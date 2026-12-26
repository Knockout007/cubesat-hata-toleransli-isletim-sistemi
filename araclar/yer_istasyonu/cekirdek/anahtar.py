"""Uydu ile yer istasyonunun ortak AES-128 anahtarı.

Anahtar proje kökündeki uydu.key dosyasında durur ve git'e girmez. Kart derlemesi de aynı dosyayı okur (K-037).
"""

import re
import secrets
from pathlib import Path

ANAHTAR_BOYU = 16
VARSAYILAN_YOL = Path(__file__).resolve().parents[3] / "uydu.key"

_BICIM = re.compile(rf"[0-9a-f]{{{2 * ANAHTAR_BOYU}}}")


class AnahtarHatasi(RuntimeError):
    """Mesajlarında anahtarın kendisi yazmaz; log'a veya ekrana düşmemelidir."""


def oku(yol: Path = VARSAYILAN_YOL) -> bytes:
    try:
        metin = yol.read_text(encoding="ascii", errors="replace").strip()
    except FileNotFoundError:
        raise AnahtarHatasi(f"{yol} yok. Oluşturmak için: python -m araclar.yer_istasyonu.anahtar_uret") from None
    if not _BICIM.fullmatch(metin):
        raise AnahtarHatasi(f"{yol} içinde tek satırda {2 * ANAHTAR_BOYU} küçük onaltılık basamak olmalı")
    return bytes.fromhex(metin)


def uret(yol: Path = VARSAYILAN_YOL) -> None:
    """Rastgele yeni bir anahtar yazar. Dosya varsa FileExistsError: karttaki program eski anahtarla kalırdı."""
    with yol.open("x", encoding="ascii", newline="\n") as dosya:
        dosya.write(secrets.token_hex(ANAHTAR_BOYU) + "\n")
