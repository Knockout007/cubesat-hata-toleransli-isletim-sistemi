"""Güç kararı oylamasının ve görev kurtarmanın log satırlarını okur (D4 ve D8)."""

import re
from dataclasses import dataclass

MERHABA = "merhaba, kup uydu"

_TUR = re.compile(
    r"\[oylama\] tur (\d+), oylar (\S) (\S) (\S), karar (\w+)"
    r"(?:, UYUSMAZLIK (maskelendi|cogunluk yok))?, zaman (\d+) ms"
)
_KURTARMA = re.compile(r"\[denetim\] (\w+) gorevi (yeniden baslatildi|baslatilamadi), .*zaman (\d+) ms")


@dataclass(frozen=True)
class Tur:
    """Bir oylama turu. Oylar kopya sırasıyla: 0 NORMAL, 1 DUSUK_GUC, 2 GUVENLI, - oy gelmedi."""

    no: int
    oylar: str
    karar: str
    uyusmazlik: bool
    cogunluk_var: bool
    zaman_ms: int


@dataclass(frozen=True)
class Kurtarma:
    gorev: str
    basarili: bool
    zaman_ms: int


def turu_coz(metin: str) -> Tur | None:
    if (e := _TUR.search(metin)) is None:
        return None
    return Tur(int(e[1]), e[2] + e[3] + e[4], e[5], e[6] is not None, e[6] != "cogunluk yok", int(e[7]))


def kurtarmayi_coz(metin: str) -> Kurtarma | None:
    if (e := _KURTARMA.search(metin)) is None:
        return None
    return Kurtarma(e[1], e[2] == "yeniden baslatildi", int(e[3]))
