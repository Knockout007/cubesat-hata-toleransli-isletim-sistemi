"""G5: Yazılım ve donanım watchdog'unun kurtarma süreleri (D5 deneyi)."""

import statistics

from matplotlib.lines import Line2D

from araclar.analiz.grafik import MAVI, METIN, TURUNCU, Grafik
from araclar.analiz.olcum_dosyasi import OlcumDosyasi

SUTUNLAR = (
    ("dongu", "Sonsuz döngü"),
    ("bloke", "Deadlock"),
    ("hardfault", "HardFault"),
    ("denetleyici", "Denetleyici\ndurdu"),
)
KATMANLAR = {
    "yazilim": ("Yazılım watchdog'u: yalnızca görev yeniden başlar", MAVI),
    "donanim": ("Donanım watchdog'u: tüm kart resetlenir", TURUNCU),
}


class WatchdogGrafigi(Grafik):
    kod = "G5"
    kaynak = "d5_watchdog.csv"
    baslik = "Hatadan sonra hizmete dönüş süresi"

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        eksen = sekil.subplots()
        etiketler = []
        for yer, (hata, ad) in enumerate(SUTUNLAR):
            grup = [satir for satir in olcum.satirlar if satir["hata"] == hata]
            sureler = [float(satir["hizmet_ms"]) for satir in grup if satir["basarili"] == "1"]
            etiketler.append(f"{ad}\n{len(sureler)}/{len(grup)} kurtarma")
            if sureler:
                self._kutu_ciz(eksen, yer, sureler, KATMANLAR[grup[0]["katman"]][1])
        eksen.set_xticks(range(len(SUTUNLAR)), etiketler)
        eksen.set_xlim(-0.6, len(SUTUNLAR) - 0.4)
        eksen.set_ylim(bottom=0)
        eksen.set_ylabel("Hizmete dönüş süresi (ms)")
        eksen.grid(axis="x", visible=False)
        isaretler = [Line2D([], [], color=renk, linewidth=6, label=ad) for ad, renk in KATMANLAR.values()]
        sekil.legend(handles=isaretler, loc="outside lower center", ncols=2, fontsize=9)

    @staticmethod
    def _kutu_ciz(eksen, yer: int, sureler: list[float], renk: str) -> None:
        cizgi = {"color": renk, "linewidth": 1.4}
        # whis=(0, 100): bıyıklar en küçük ve en büyük ölçüme uzanır, hiçbir deneme gizlenmez.
        eksen.boxplot(
            sureler,
            positions=[yer],
            widths=0.5,
            whis=(0, 100),
            patch_artist=True,
            manage_ticks=False,
            boxprops={"facecolor": renk + "40", "edgecolor": renk, "linewidth": 1.4},
            medianprops={"color": METIN, "linewidth": 1.6},
            whiskerprops=cizgi,
            capprops=cizgi,
        )
        eksen.annotate(
            f"medyan {statistics.median(sureler):.0f} ms",
            (yer, max(sureler)),
            xytext=(0, 6),
            textcoords="offset points",
            ha="center",
            fontsize=9,
        )
