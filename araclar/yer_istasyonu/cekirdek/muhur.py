"""Paketlerin AES-128-GCM ile şifrelenmesi ve açılması. Kart tarafı: kaynak/guvenlik/paket_muhru.hpp."""

import struct

from cryptography.exceptions import InvalidTag
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

from araclar.yer_istasyonu.cekirdek.paket import ETIKET_BOYU, Paket, SifreliPaket, baslik_baytlari

UYDU_KIMLIGI = 1
YER_KIMLIGI = 2

# Önce gönderenin kimliği, sonra sayaç. Kimlik olmasaydı iki uç aynı nonce'u kullanabilirdi (K-035).
_NONCE = struct.Struct("<IQ")


class RedHatasi(ValueError):
    """Yolda bozulmamış ama kabul edilmeyen paket."""


class Muhur:
    def __init__(self, anahtar: bytes, kimlik: int = YER_KIMLIGI, karsi_kimlik: int = UYDU_KIMLIGI):
        self._aes = AESGCM(anahtar)
        self._kimlik = kimlik
        self._karsi_kimlik = karsi_kimlik

    def muhurle(self, paket: Paket) -> SifreliPaket:
        """paket.sayac daha önce hiç kullanılmamış olmalıdır."""
        baslik = baslik_baytlari(paket.tur, self._kimlik, paket.sayac)
        sonuc = self._aes.encrypt(_NONCE.pack(self._kimlik, paket.sayac), paket.yuk, baslik)
        return SifreliPaket(paket.tur, self._kimlik, paket.sayac, sonuc[:-ETIKET_BOYU], sonuc[-ETIKET_BOYU:])

    def ac(self, paket: SifreliPaket) -> Paket:
        """Kabul edilmeyen pakette RedHatasi. Tekrarlanan paketi fark etmez (tekrar_penceresi)."""
        if paket.cihaz != self._karsi_kimlik:
            raise RedHatasi(f"beklenmeyen gönderen: {paket.cihaz}")
        baslik = baslik_baytlari(paket.tur, paket.cihaz, paket.sayac)
        try:
            yuk = self._aes.decrypt(_NONCE.pack(paket.cihaz, paket.sayac), paket.yuk + paket.etiket, baslik)
        except InvalidTag:
            raise RedHatasi("etiket tutmuyor: paket değiştirilmiş veya anahtarlar farklı") from None
        return Paket(paket.tur, paket.sayac, yuk)
