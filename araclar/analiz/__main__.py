"""Rapor grafiklerini ve tablolarını üretir. Proje kökünden çalıştırılır: python -m araclar.analiz [G1 T2 ...]"""

import sys
from pathlib import Path

from araclar.analiz.g1_ecc import EccGrafigi
from araclar.analiz.g2_scrubbing import ScrubbingGrafigi
from araclar.analiz.g3_tmr import TmrGrafigi
from araclar.analiz.g4_gorev_tmr import GorevTmrGrafigi
from araclar.analiz.g5_watchdog import WatchdogGrafigi
from araclar.analiz.g6a_bellek import BellekGrafigi
from araclar.analiz.g6b_islemci import IslemciGrafigi
from araclar.analiz.g7_ber import BerGrafigi
from araclar.analiz.g8_yorunge import YorungeGrafigi
from araclar.analiz.g9_kampanya import KampanyaGrafigi
from araclar.analiz.grafik import Grafik
from araclar.analiz.t1_cevrimler import CevrimTablosu
from araclar.analiz.t2_saldirilar import SaldiriTablosu
from araclar.analiz.t3_kampanya import KampanyaTablosu

PROJE_KOKU = Path(__file__).resolve().parents[2]
HAM_KLASOR = PROJE_KOKU / "olcumler" / "ham"
GRAFIK_KLASORU = PROJE_KOKU / "olcumler" / "grafikler"

GRAFIKLER: tuple[Grafik, ...] = (
    EccGrafigi(),
    ScrubbingGrafigi(),
    TmrGrafigi(),
    GorevTmrGrafigi(),
    WatchdogGrafigi(),
    BellekGrafigi(),
    IslemciGrafigi(),
    BerGrafigi(),
    YorungeGrafigi(),
    KampanyaGrafigi(),
    CevrimTablosu(),
    SaldiriTablosu(),
    KampanyaTablosu(),
)


def main(istenenler: list[str]) -> int:
    kodlar = {grafik.kod for grafik in GRAFIKLER}
    bilinmeyen = set(istenenler) - kodlar
    if bilinmeyen:
        print(f"Bilinmeyen grafik: {', '.join(sorted(bilinmeyen))}. Seçenekler: {', '.join(sorted(kodlar))}")
        return 1

    for grafik in GRAFIKLER:
        if istenenler and grafik.kod not in istenenler:
            continue
        if eksik := grafik.eksik_olcumler(HAM_KLASOR):
            print(f"{grafik.kod} atlandı: {', '.join(eksik)} henüz ölçülmedi.")
            continue
        print(grafik.uret(HAM_KLASOR, GRAFIK_KLASORU).relative_to(PROJE_KOKU))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
