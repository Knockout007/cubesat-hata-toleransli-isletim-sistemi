"""Kart ile yer istasyonunun arasına giren saldırgan: geçen paketin bir kopyasını bozar. Anahtarı bilmez."""

import random
from dataclasses import replace

from araclar.yer_istasyonu.cekirdek.ayirici import AkisAyirici
from araclar.yer_istasyonu.cekirdek.paket import SifreliPaket, cerceve_coz, cerceve_yap
from araclar.yer_istasyonu.cekirdek.seri_hat import Hat


class AradakiHat:
    """İstenmedikçe baytları olduğu gibi geçirir.

    Bozulan paketin CRC'si yeniden hesaplanır; yoksa şifreleme değil, hattaki gürültü denetimi sınanırdı (K-038).
    """

    def __init__(self, hat: Hat):
        self._hat = hat
        self._ayirici = AkisAyirici()
        self._son_paket: SifreliPaket | None = None
        self._gideni_boz = False
        self._sokulacak = b""
        self._sessiz = False  # Son okuma boş döndü.

    @property
    def in_waiting(self) -> int:
        return self._hat.in_waiting

    @property
    def sahte_bekliyor(self) -> bool:
        return bool(self._sokulacak)

    def gideni_boz(self) -> None:
        """Karta gönderilecek sıradaki paketi bozar."""
        self._gideni_boz = True

    def sahte_sok(self) -> bool:
        """Karttan gelen son paketin bozuk kopyasını hatta ekler. Henüz paket gelmediyse False."""
        if self._son_paket is None:
            return False
        self._sokulacak = cerceve_yap(_biti_cevir(self._son_paket))
        return True

    def read(self, size: int) -> bytes:
        baytlar = self._hat.read(size)
        paketler = self._ayirici.ekle(baytlar) if baytlar else self._ayirici.hat_sustu()
        for paket in paketler:
            if isinstance(paket, SifreliPaket):
                self._son_paket = paket
        # Sahte paket iki sessiz okumadan sonra girer; gerçek bir çerçevenin ortasına düşüp onu bozmaz.
        if not baytlar and self._sessiz and self._sokulacak:
            baytlar, self._sokulacak = self._sokulacak, b""
        self._sessiz = not baytlar
        return baytlar

    def write(self, veri: bytes) -> int | None:
        if self._gideni_boz:
            self._gideni_boz = False
            veri = cerceve_yap(_biti_cevir(cerceve_coz(veri[1:-1])))
        return self._hat.write(veri)

    def close(self) -> None:
        self._hat.close()


def _biti_cevir(paket: SifreliPaket) -> SifreliPaket:
    """Şifreli yükte rastgele tek bir bit. En küçük değişiklik, fark edilmesi en zor olandır."""
    yuk = bytearray(paket.yuk)
    bit = random.randrange(len(yuk) * 8)
    yuk[bit // 8] ^= 1 << (bit % 8)
    return replace(paket, yuk=bytes(yuk))
