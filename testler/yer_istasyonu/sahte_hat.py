"""Seri portun sahtesi: saati sanaldır, gönderilen komutlara kart gibi cevap verir."""

from collections import deque

from araclar.yer_istasyonu.cekirdek.paket import Paket, PaketTuru, Sonuc, cerceve_coz, cerceve_yap


class SahteHat:
    """`parcalar` okunma sırasıyla verilir; boş parça hattın sustuğu andır."""

    BEKLEME_S = 0.05

    def __init__(self, parcalar=(), yutulan_komut: int = 0):
        self._parcalar = deque(parcalar)
        self._yutulan = yutulan_komut  # Baştaki bu kadar komut kaybolur, cevapsız kalır.
        self._sira = 0
        self.an = 0.0
        self.gelen: list[Paket] = []
        self.ham: list[bytes] = []
        self.kapandi = False

    def saat(self) -> float:
        return self.an

    @property
    def in_waiting(self) -> int:
        return len(self._parcalar[0]) if self._parcalar else 0

    def read(self, size: int) -> bytes:
        parca = self._parcalar.popleft() if self._parcalar else b""
        if not parca:
            self.an += self.BEKLEME_S
        return parca

    def write(self, veri: bytes) -> int:
        self.ham.append(veri)
        komut = cerceve_coz(veri[1:-1])
        if komut is not None:
            self.gelen.append(komut)
            if len(self.gelen) > self._yutulan:
                cevap = komut.sira.to_bytes(2, "little") + bytes([komut.tur, Sonuc.BASARILI])
                self.ekle(b"[led] tur 1\r\n", self.paket(PaketTuru.CEVAP, cevap))
        return len(veri)

    def close(self) -> None:
        self.kapandi = True

    def ekle(self, *parcalar: bytes) -> None:
        self._parcalar.extend(parcalar)

    def paket(self, tur: int, yuk: bytes) -> bytes:
        self._sira += 1
        return cerceve_yap(Paket(tur, self._sira - 1, yuk))
