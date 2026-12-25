"""G3: Üç kopya (TMR) ve düzenli onarımın yanlış okumalara etkisi (D3 deneyi)."""

from matplotlib.lines import Line2D
from matplotlib.ticker import FuncFormatter

from araclar.analiz.grafik import IKINCIL_METIN, MAVI, TURUNCU, YESIL, Grafik, yuzde
from araclar.analiz.olcum_dosyasi import OlcumDosyasi

YAPILANDIRMALAR = (
    ("korumasiz", "Korumasız", TURUNCU),
    ("tmr", "TMR", MAVI),
    ("tmr_onarimli", "TMR + düzenli onarım", YESIL),
)

# Logaritmik eksende sıfır gösterilemez; hiç hata görülmeyen noktalar bu seviyeye ayrı işaretle konur.
SIFIR_SEVIYESI = 1e-6


class TmrGrafigi(Grafik):
    kod = "G3"
    kaynak = "d3_tmr.csv"
    baslik = "Üç kopya sessiz hataları azaltır; değeri ayakta tutan düzenli onarımdır"
    boyut_inc = (7.6, 4.4)

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        sol, sag = sekil.subplots(1, 2, sharex=True, sharey=True)
        self._panel_ciz(sol, olcum, "Sessiz yanlış okuma (SDC)", ("sessiz_yanlis",))
        tum_basarisizlar = ("sessiz_yanlis", "duzeltilemedi")
        self._panel_ciz(sag, olcum, "Doğru değerin alınamadığı tüm okumalar", tum_basarisizlar)
        sol.set_ylabel("Tüm okumalar içindeki payı")
        for eksen in (sol, sag):
            eksen.set_xlabel("Hata oranı (bit başına saniyede)")

        isaretler = [
            Line2D([], [], color=renk, marker="o", markeredgecolor="white", markersize=7, label=ad)
            for _, ad, renk in YAPILANDIRMALAR
        ]
        okuma = int(olcum.satirlar[0]["okuma"]) // 1_000_000
        isaretler.append(
            Line2D(
                [],
                [],
                color=IKINCIL_METIN,
                marker="v",
                markerfacecolor="white",
                linestyle="",
                label=f"{okuma} milyon okumada 0",
            )
        )
        sekil.legend(handles=isaretler, loc="outside lower center", ncols=len(isaretler), fontsize=9)

    @staticmethod
    def _panel_ciz(eksen, olcum: OlcumDosyasi, baslik: str, alanlar: tuple[str, ...]) -> None:
        for sira, (ad, _, renk) in enumerate(YAPILANDIRMALAR):
            satirlar = [s for s in olcum.satirlar if s["yapilandirma"] == ad]
            noktalar = [
                (float(s["hata_orani_bit_s"]), sum(int(s[alan]) for alan in alanlar) / int(s["okuma"]))
                for s in satirlar
            ]
            gorulen = [(x, y) for x, y in noktalar if y > 0]
            sifirlar = [x for x, y in noktalar if y == 0]
            x, y = zip(*gorulen, strict=True)
            eksen.plot(x, y, color=renk, marker="o", markersize=7, markeredgecolor="white", zorder=3 + sira)
            if sifirlar:
                # Aynı noktada iki yapılandırma da sıfırsa işaretler üst üste binmesin diye boyları farklıdır.
                eksen.plot(
                    sifirlar,
                    [SIFIR_SEVIYESI] * len(sifirlar),
                    color=renk,
                    marker="v",
                    markersize=12 - 3 * sira,
                    markerfacecolor="white",
                    markeredgewidth=1.6,
                    linestyle="",
                    zorder=3 + sira,
                )
        eksen.set_title(baslik)
        eksen.set_xscale("log")
        eksen.set_yscale("log")
        eksen.set_ylim(SIFIR_SEVIYESI / 1.8, 1.5)
        eksen.set_yticks([1e-6, 1e-5, 1e-4, 1e-3, 1e-2, 1e-1, 1])
        eksen.yaxis.set_major_formatter(FuncFormatter(TmrGrafigi._eksen_etiketi))
        eksen.minorticks_off()

    @staticmethod
    def _eksen_etiketi(deger: float, _sira) -> str:
        return "0" if deger <= SIFIR_SEVIYESI else yuzde(deger)
