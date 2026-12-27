"""Yörüngenin zaman çizelgesi: gölge, SAA geçişi ve yer istasyonu penceresi.

Yaklaşık 90 dakikalık alçak yörünge 90 saniyeye sıkıştırılır; 1 saniye yörüngede 1 dakikadır. Yörünge gölgenin
başında başlar. SAA'nın ve pencerenin yeri temsilidir (K-042): gerçekte her turda değişirler, bazı turlarda hiç
yaşanmazlar.
"""

from dataclasses import dataclass
from itertools import groupby

YORUNGE_S = 90.0


@dataclass(frozen=True)
class Evre:
    ad: str
    bas: float
    son: float

    def icinde(self, saniye: float) -> bool:
        """saniye, yörüngenin başından itibarendir."""
        return self.bas <= saniye < self.son


GOLGE = Evre("gölge", 0.0, 30.0)
SAA = Evre("SAA", 48.0, 60.0)
PENCERE = Evre("görüş penceresi", 70.0, 78.0)


def araliklar(zamanlar: list[float], isaretli: list[bool]) -> list[tuple[float, float]]:
    """İşaretli örneklerin kesintisiz sürdüğü zaman aralıkları. Grafikler bunları gölgeler."""
    sonuc = []
    for isaret, grup in groupby(range(len(zamanlar)), key=isaretli.__getitem__):
        sira = list(grup)
        if isaret:
            sonuc.append((zamanlar[sira[0]], zamanlar[min(sira[-1] + 1, len(zamanlar) - 1)]))
    return sonuc
