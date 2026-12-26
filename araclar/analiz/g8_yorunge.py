"""G8: Yörünge boyunca batarya doluluğu, yük akımları ve güç modu (D8 deneyi)."""

from araclar.analiz.grafik import IKINCIL_METIN, MAVI, METIN, TURUNCU, YESIL, Grafik
from araclar.analiz.olcum_dosyasi import OlcumDosyasi
from araclar.senaryo import yorunge_deneyi as d8

MODLAR = ("GUVENLI", "DUSUK_GUC", "NORMAL")
YUKLER = (("radyo_ua", "Radyo", MAVI), ("isitici_ua", "Isıtıcı", TURUNCU), ("faydali_yuk_ua", "Faydalı yük", YESIL))
GOLGE_RENGI = "#eeeeee"


class YorungeGrafigi(Grafik):
    kod = "G8"
    kaynak = "d8_yorunge.csv"
    baslik = "Yörüngede batarya, yük akımları ve güç modu"
    boyut_inc = (6.8, 5.6)

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        zaman = [float(s["zaman_s"]) for s in olcum.satirlar]
        eksenler = sekil.subplots(3, 1, sharex=True, height_ratios=(1.3, 1.3, 0.8))
        golgeler = d8.golge_araliklari(
            [(an, s["guneste"] == "1") for an, s in zip(zaman, olcum.satirlar, strict=True)]
        )
        for eksen in eksenler:
            for bas, son in golgeler:
                eksen.axvspan(bas, son, color=GOLGE_RENGI, linewidth=0, zorder=0)

        doluluk, akim, mod = eksenler
        self._doluluk_ciz(doluluk, zaman, [int(s["doluluk_binde"]) / 10 for s in olcum.satirlar])
        for alan, ad, renk in YUKLER:
            akim.plot(zaman, [int(s[alan]) / 1000 for s in olcum.satirlar], color=renk, label=ad, linewidth=1.4)
        akim.set_ylabel("Akım (mA)")
        akim.set_ylim(bottom=0)
        akim.legend(loc="lower left", bbox_to_anchor=(0, 1), ncols=len(YUKLER), fontsize=8, borderaxespad=0)
        mod.step(zaman, [MODLAR.index(s["mod"]) for s in olcum.satirlar], where="post", color=METIN)
        mod.set_yticks(range(len(MODLAR)), MODLAR)
        mod.set_ylim(-0.4, len(MODLAR) - 0.6)
        mod.set_ylabel("Güç modu")
        mod.set_xlabel("Zaman (s) · gri bölgeler gölge · 1 saniye, yörüngede 1 dakika")
        mod.set_xlim(zaman[0], zaman[-1])

    @staticmethod
    def _doluluk_ciz(eksen, zaman: list[float], doluluk: list[float]) -> None:
        eksen.plot(zaman, doluluk, color=MAVI)
        for esik, ad in ((d8.DUSUK_GUCE_GIRIS, "DUSUK_GUC'e giriş"), (d8.GUVENLIYE_GIRIS, "GUVENLI'ye giriş")):
            eksen.axhline(esik / 10, color=IKINCIL_METIN, linestyle="--", linewidth=1)
            eksen.annotate(
                ad,
                (1, esik / 10),
                xycoords=("axes fraction", "data"),
                xytext=(-3, 3),
                textcoords="offset points",
                ha="right",
                fontsize=8,
                color=IKINCIL_METIN,
            )
        eksen.set_ylim(0, 105)
        eksen.set_ylabel("Batarya (%)")
