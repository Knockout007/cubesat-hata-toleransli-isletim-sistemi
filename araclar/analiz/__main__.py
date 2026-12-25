"""Rapor grafiklerini üretir. Proje kökünden çalıştırılır: python -m araclar.analiz [G1 G2 ...]"""

import sys
from pathlib import Path

from araclar.analiz.g1_ecc import EccGrafigi
from araclar.analiz.g2_scrubbing import ScrubbingGrafigi
from araclar.analiz.g3_tmr import TmrGrafigi
from araclar.analiz.grafik import Grafik

PROJE_KOKU = Path(__file__).resolve().parents[2]
HAM_KLASOR = PROJE_KOKU / "olcumler" / "ham"
GRAFIK_KLASORU = PROJE_KOKU / "olcumler" / "grafikler"

GRAFIKLER: tuple[Grafik, ...] = (EccGrafigi(), ScrubbingGrafigi(), TmrGrafigi())


def main(istenenler: list[str]) -> int:
    kodlar = {grafik.kod for grafik in GRAFIKLER}
    bilinmeyen = set(istenenler) - kodlar
    if bilinmeyen:
        print(f"Bilinmeyen grafik: {', '.join(sorted(bilinmeyen))}. Seçenekler: {', '.join(sorted(kodlar))}")
        return 1

    for grafik in GRAFIKLER:
        if not istenenler or grafik.kod in istenenler:
            print(grafik.uret(HAM_KLASOR, GRAFIK_KLASORU).relative_to(PROJE_KOKU))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
