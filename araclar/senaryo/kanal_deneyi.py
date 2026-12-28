"""D7'nin kanal hatası bölümü: gürültülü hattan geçen telemetrinin ne kadarı yer istasyonuna sağlam ulaşır?

Paketleri bilgisayar üretir, kart gerekmez. Biçim, şifreleme ve çözme gerçek telemetridekiyle aynıdır (K-050).
"""

import math
import random
from collections import deque
from collections.abc import Iterator
from dataclasses import dataclass
from enum import StrEnum

from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.gurultulu_hat import GurultuluHat
from araclar.yer_istasyonu.cekirdek.muhur import UYDU_KIMLIGI, YER_KIMLIGI, Muhur
from araclar.yer_istasyonu.cekirdek.tekrar_penceresi import DONEM_BIT
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import LogSatiri, Reddedilen, YerIstasyonu

BER_DEGERLERI = (1e-6, 1e-5, 1e-4, 1e-3, 1e-2)

_ANAHTAR_BOYU = 16
_ZAMAN_BOYU = 4
_PERIYOT_MS = 1000  # Kart DURUM paketini saniyede bir gönderir.


class Sonuc(StrEnum):
    ULASTI = "ulasti"
    KAYIP = "kayip"  # Çerçeve bozuk bulundu ve atıldı.
    REDDEDILDI = "reddedildi"  # CRC bozulmayı kaçırdı, şifrelemenin etiketi yakaladı.
    YANLIS = "yanlis"  # Gönderilenden farklı bir veri kabul edildi; hiç olmamalıdır.


@dataclass(frozen=True)
class Gonderim:
    ber: float
    paket: int
    bit: int  # Çerçevenin sınır baytlarıyla birlikte hattaki uzunluğu.
    cevrilen_bit: int
    sonuc: Sonuc

    @property
    def beklenen(self) -> bool:
        """Dokunulmamış paket ulaşmalı, tek biti bile bozulan paket ulaşmamalıdır."""
        return (self.sonuc == Sonuc.ULASTI) == (self.cevrilen_bit == 0) and self.sonuc != Sonuc.YANLIS


@dataclass(frozen=True)
class BerOzeti:
    ber: float
    paket: int
    ulasan: int
    teorik_oran: float

    @property
    def oran(self) -> float:
        return self.ulasan / self.paket

    @property
    def sapma(self) -> float:
        """Ölçümün teoriden, şansa bağlı beklenen dalgalanmanın (standart sapma) kaç katı uzaklaştığı."""
        dalgalanma = math.sqrt(self.teorik_oran * (1 - self.teorik_oran) / self.paket)
        return abs(self.oran - self.teorik_oran) / dalgalanma


class _TelemetriHatti:
    """Her okumada sıradaki çerçeveyi verir."""

    def __init__(self) -> None:
        self._cerceveler: deque[bytes] = deque()

    @property
    def in_waiting(self) -> int:
        return len(self._cerceveler[0]) if self._cerceveler else 0

    def ekle(self, cerceve: bytes) -> None:
        self._cerceveler.append(cerceve)

    def read(self, size: int) -> bytes:
        return self._cerceveler.popleft() if self._cerceveler else b""

    def write(self, veri: bytes) -> int:
        return len(veri)

    def close(self) -> None:
        pass


def tara(paket_sayisi: int, seed: int, ber_degerleri: tuple[float, ...] = BER_DEGERLERI) -> Iterator[Gonderim]:
    """Her BER değeri için `paket_sayisi` DURUM paketi gönderir."""
    for sira, ber in enumerate(ber_degerleri):
        # Seed'ler farklıdır; aynı olsaydı bütün BER değerleri aynı şans dizisini paylaşır, ölçümler bağımsız olmazdı.
        yield from _bir_ber(ber, paket_sayisi, seed + sira)


def _bir_ber(ber: float, paket_sayisi: int, seed: int) -> Iterator[Gonderim]:
    # Deneye özel anahtar: uydunun gerçek anahtarı gerekmez.
    anahtar = random.Random(seed).randbytes(_ANAHTAR_BOYU)
    uydu = Muhur(anahtar, UYDU_KIMLIGI, YER_KIMLIGI)
    hat = _TelemetriHatti()
    gurultu = GurultuluHat(hat, ber, seed)
    istasyon = YerIstasyonu(gurultu, anahtar)
    for no in range(1, paket_sayisi + 1):
        paket = _durum_paketi(no)
        cerceve = p.cerceve_yap(uydu.muhurle(paket))
        onceki = gurultu.cevrilen_bit
        hat.ekle(cerceve)
        icerikler = [olay.icerik for olay in istasyon.oku()]
        sonuc = _siniflandir(icerikler, p.telemetriyi_coz(paket))
        yield Gonderim(ber, no, len(cerceve) * 8, gurultu.cevrilen_bit - onceki, sonuc)


def _durum_paketi(no: int) -> p.Paket:
    """Zaman alanı paketin numarasını taşır. Ötekiler sıfırdır; şifrelendikten sonra hepsi rastgele görünür."""
    yuk = (no * _PERIYOT_MS).to_bytes(_ZAMAN_BOYU, "little") + bytes(p.DURUM_BOYU - _ZAMAN_BOYU)
    return p.Paket(p.PaketTuru.DURUM, (1 << DONEM_BIT) + no, yuk)


def _siniflandir(icerikler: list, gonderilen: p.Telemetri) -> Sonuc:
    # Yazdırılabilir karakterlerden oluşan bozuk parça log satırı sanılabilir; telemetri sayılmaz.
    paketler = [icerik for icerik in icerikler if not isinstance(icerik, LogSatiri)]
    if not paketler:
        return Sonuc.KAYIP
    if any(icerik != gonderilen and not isinstance(icerik, Reddedilen) for icerik in paketler):
        return Sonuc.YANLIS
    return Sonuc.ULASTI if gonderilen in paketler else Sonuc.REDDEDILDI


def teorik_basari(ber: float, bit: int) -> float:
    """Bağımsız bozulan `bit` bitin hepsinin sağlam kalma olasılığı."""
    return (1 - ber) ** bit


def ozetle(gonderimler: list[Gonderim]) -> list[BerOzeti]:
    """BER değerleri ölçüldükleri sırayla döner."""
    ozetler = []
    for ber in dict.fromkeys(gonderim.ber for gonderim in gonderimler):
        grup = [gonderim for gonderim in gonderimler if gonderim.ber == ber]
        ulasan = sum(gonderim.sonuc == Sonuc.ULASTI for gonderim in grup)
        ozetler.append(BerOzeti(ber, len(grup), ulasan, teorik_basari(ber, grup[0].bit)))
    return ozetler
