"""G2: Tarama (scrubbing) aralığının kurtarılamayan hata oranına etkisi (D2 deneyi)."""

import math

import numpy as np
from matplotlib.lines import Line2D

from araclar.analiz.grafik import IKINCIL_METIN, MAVI_TONLARI, Grafik
from araclar.analiz.istatistik import poisson_yaricapi, teorik_kayip_orani
from araclar.analiz.olcum_dosyasi import OlcumDosyasi


def bilimsel(deger: float) -> str:
    """3e-06 -> '3×10⁻⁶' (mathtext)."""
    us = math.floor(math.log10(deger) + 1e-9)
    katsayi = round(deger / 10**us)
    onek = "" if katsayi == 1 else rf"{katsayi}\times"
    return rf"${onek}10^{{{us}}}$"


class ScrubbingGrafigi(Grafik):
    kod = "G2"
    kaynak = "d2_scrubbing.csv"
    baslik = "Bellek ne kadar seyrek taranırsa o kadar çok kelime kaybedilir"

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        eksen = sekil.add_subplot()
        kelime_sayisi = int(olcum.yapilandirma["kelime"])
        oranlar = sorted({float(satir["hata_orani_bit_s"]) for satir in olcum.satirlar})
        for hata_orani, renk in zip(oranlar, MAVI_TONLARI, strict=True):
            satirlar = [s for s in olcum.satirlar if float(s["hata_orani_bit_s"]) == hata_orani]
            self._seri_ciz(eksen, hata_orani, satirlar, kelime_sayisi, renk)

        eksen.set_xscale("log")
        eksen.set_yscale("log")
        eksen.set_xlim(right=12000)  # Sağda çizgi adlarına yer.
        eksen.set_xlabel("Tarama aralığı T (saniye)")
        eksen.set_ylabel("Saniyede kaybedilen kelime")
        eksen.set_title(f"{kelime_sayisi} kelimelik bellek. λ: bit başına saniyede hata", color=IKINCIL_METIN)
        eksen.minorticks_off()
        sekil.legend(
            handles=[
                Line2D([], [], color=IKINCIL_METIN, label="Teori"),
                Line2D(
                    [],
                    [],
                    color=IKINCIL_METIN,
                    marker="o",
                    markersize=4,
                    linestyle="",
                    label="Simülasyon (%95 güven aralığı)",
                ),
            ],
            loc="outside lower center",
            ncols=2,
        )

    @staticmethod
    def _seri_ciz(
        eksen, hata_orani: float, satirlar: list[dict[str, str]], kelime_sayisi: int, renk: str
    ) -> None:
        araliklar = np.array([float(s["tarama_araligi_s"]) for s in satirlar])
        kayiplar = np.array([int(s["algilanan_kayip"]) + int(s["sessiz_kayip"]) for s in satirlar])
        sureler = np.array([float(s["toplam_sure_s"]) for s in satirlar])
        hata_payi = np.array([poisson_yaricapi(int(k)) for k in kayiplar]) / sureler

        egri_t = np.geomspace(araliklar.min(), araliklar.max(), 200)
        egri = [teorik_kayip_orani(hata_orani, t, kelime_sayisi) for t in egri_t]
        eksen.plot(egri_t, egri, color=renk)
        eksen.errorbar(
            araliklar,
            kayiplar / sureler,
            yerr=hata_payi,
            fmt="o",
            color=renk,
            markersize=4,
            elinewidth=1.2,
            capsize=5,
            capthick=1.2,
        )
        eksen.annotate(
            f"λ = {bilimsel(hata_orani)}",
            (egri_t[-1], egri[-1]),
            xytext=(9, 0),
            textcoords="offset points",
            va="center",
        )
