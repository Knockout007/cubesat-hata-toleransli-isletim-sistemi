"""Seri portun sahtesi: saati sanaldır, gönderilen komutlara kart gibi cevap verir."""

from collections import deque

from araclar.yer_istasyonu.cekirdek.muhur import UYDU_KIMLIGI, YER_KIMLIGI, Muhur
from araclar.yer_istasyonu.cekirdek.paket import Paket, PaketTuru, Sonuc, cerceve_coz, cerceve_yap
from araclar.yer_istasyonu.cekirdek.tekrar_penceresi import DONEM_BIT

ANAHTAR = bytes(range(16))
DONEM = 7
UYDU = Muhur(ANAHTAR, UYDU_KIMLIGI, YER_KIMLIGI)


def cerceve(tur: int, numara: int, yuk: bytes = b"", donem: int = DONEM, muhur: Muhur = UYDU) -> bytes:
    """Uydunun o dönemdeki `numara`ncı paketi, hatta göründüğü gibi."""
    return cerceve_yap(muhur.muhurle(Paket(tur, (donem << DONEM_BIT) + numara, yuk)))


class SahteHat:
    """`parcalar` okunma sırasıyla verilir; boş parça hattın sustuğu andır."""

    BEKLEME_S = 0.05
    ILK_NUMARA = 1000  # Testlerin elle verdiği paketlerle karışmasın.

    def __init__(self, parcalar=(), yutulan_komut: int = 0):
        self._parcalar = deque(parcalar)
        self._yutulan = yutulan_komut  # Baştaki bu kadar komut kaybolur, cevapsız kalır.
        self._numara = self.ILK_NUMARA
        self.donem = DONEM
        self.an = 0.0
        self.gelen: list[Paket] = []  # Çözülmüş, dönemi çıkarılmış komutlar.
        self.reddedilen = 0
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
        sifreli = cerceve_coz(veri[1:-1])
        if sifreli is not None:
            self._komutu_al(UYDU.ac(sifreli))
        return len(veri)

    def close(self) -> None:
        self.kapandi = True

    def ekle(self, *parcalar: bytes) -> None:
        self._parcalar.extend(parcalar)

    def paket(self, tur: int, yuk: bytes) -> bytes:
        self._numara += 1
        return cerceve(tur, self._numara, yuk, self.donem)

    def _komutu_al(self, komut: Paket) -> None:
        if int.from_bytes(komut.yuk[:4], "little") != self.donem:
            self.reddedilen += 1
            return
        self.gelen.append(Paket(komut.tur, komut.sayac, komut.yuk[4:]))
        if len(self.gelen) > self._yutulan:
            cevap = komut.sayac.to_bytes(8, "little") + bytes([komut.tur, Sonuc.BASARILI])
            self.ekle(b"[led] tur 1\r\n", self.paket(PaketTuru.CEVAP, cevap))
