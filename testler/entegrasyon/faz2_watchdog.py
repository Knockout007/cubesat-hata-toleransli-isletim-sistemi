"""Faz 2 testi (D5): her hata türünü kartta tekrarlar, süreleri olcumler/ham/d5_watchdog.csv'ye yazar.

Proje kökünden: python -m testler.entegrasyon.faz2_watchdog [--tur 30] [--port COM5]
Kartta, commit edilmiş kodla derlenmiş program yüklü olmalı ve başka bir seri terminal açık olmamalıdır.
"""

import argparse
import statistics
import sys
from pathlib import Path

from araclar.analiz.istatistik import wilson_araligi
from araclar.hata_enjeksiyonu import watchdog_deneyi as d5
from araclar.hata_enjeksiyonu.kart import SeriKart
from araclar.hata_enjeksiyonu.olcum_kaydi import DeneyKimligi, commit_kimligi, kaydet

PROJE_KOKU = Path(__file__).resolve().parents[2]
HEDEF = PROJE_KOKU / "olcumler" / "ham" / "d5_watchdog.csv"
VARSAYILAN_SEED = 20261226


def ozetle(denemeler: list[d5.Deneme]) -> None:
    for hata in d5.HATALAR:
        grup = [deneme for deneme in denemeler if deneme.hata == hata.ad]
        basarili = [deneme for deneme in grup if deneme.basarili]
        alt, _ = wilson_araligi(len(basarili), len(grup))
        satir = f"{hata.ad:<12} {len(basarili)}/{len(grup)} kurtarma (%95 güvenle en az %{alt * 100:.0f})"
        if basarili:
            sureler = [deneme.hizmet_ms for deneme in basarili]
            satir += (
                f", hizmete dönüş medyan {statistics.median(sureler):.0f} ms,"
                f" ortalama {statistics.fmean(sureler):.0f} ± {statistics.pstdev(sureler):.0f} ms"
            )
        print(satir)


def main() -> int:
    secenekler = argparse.ArgumentParser(description="Faz 2 watchdog testi (D5)")
    secenekler.add_argument("--tur", type=int, default=30, help="her hata türü için deneme sayısı")
    secenekler.add_argument("--port", help="ör. COM5; verilmezse ST-LINK portu aranır")
    secenekler.add_argument("--seed", type=int, default=VARSAYILAN_SEED)
    girdi = secenekler.parse_args()
    if girdi.tur < 1:
        secenekler.error("--tur en az 1 olmalı")

    commit = commit_kimligi(PROJE_KOKU)
    denemeler = []
    with SeriKart(girdi.port) as kart:
        for deneme in d5.WatchdogDeneyi(kart, girdi.seed).yurut(girdi.tur):
            denemeler.append(deneme)
            sonuc = f"{deneme.hizmet_ms:.0f} ms" if deneme.basarili else f"BAŞARISIZ: {deneme.aciklama}"
            print(f"{deneme.tur:>3}/{girdi.tur} {deneme.hata:<12} {sonuc}", flush=True)

    kimlik = DeneyKimligi(
        "D5",
        "Watchdog kurtarma sureleri",
        girdi.seed,
        {
            "deneme": girdi.tur,
            "zaman_asimi_ms": d5.ZAMAN_ASIMI_MS,
            "kalp_atisi_ms": d5.KALP_ATISI_MS,
            "denetim_periyodu_ms": d5.DENETIM_PERIYODU_MS,
        },
    )
    kaydet(HEDEF, kimlik, commit, denemeler)
    ozetle(denemeler)
    basarili = all(deneme.basarili for deneme in denemeler)
    print(f"{'GEÇTİ' if basarili else 'KALDI'}: {HEDEF.relative_to(PROJE_KOKU)}")
    return 0 if basarili else 1


if __name__ == "__main__":
    sys.exit(main())
