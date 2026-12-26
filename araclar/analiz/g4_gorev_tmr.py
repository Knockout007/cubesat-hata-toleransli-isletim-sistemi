"""G4: Üç güç görevinden biri bozulduğunda oylar ve karar (D4 deneyi)."""

import statistics

from matplotlib.lines import Line2D
from matplotlib.patches import Patch

from araclar.analiz.grafik import IKINCIL_METIN, IZGARA, MAVI, METIN, TURUNCU, Grafik
from araclar.analiz.olcum_dosyasi import OlcumDosyasi

OYLAR_DOSYASI = "d4_oylar.csv"

HATALAR = (("girdi", "Girdisi bozuldu"), ("durum", "Durumu bozuldu"), ("kilit", "Sonsuz döngü"))
SATIRLAR = ("Kopya 1", "Kopya 2", "Kopya 3", "Karar")
KARAR_YERI = len(SATIRLAR) - 1
ORNEK_KOPYA = "2"  # Çizelge seçilmiş bir denemeyi değil, bu kopyanın ilk denemesini gösterir.
NORMAL, OY_YOK = "0", "-"


class GorevTmrGrafigi(Grafik):
    kod = "G4"
    kaynak = "d4_gorev_tmr.csv"
    baslik = "Tek kopya bozulunca oylar ve ortak karar"
    boyut_inc = (6.8, 4.6)

    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        oylar = OlcumDosyasi(olcum.yol.with_name(OYLAR_DOSYASI))
        # Son satır boş tutulur: açıklama tablonun altına gelir.
        izgara = sekil.add_gridspec(2, len(HATALAR), height_ratios=(1.35, 1))
        ilk = None
        for sutun, (hata, ad) in enumerate(HATALAR):
            eksen = sekil.add_subplot(izgara[0, sutun], sharey=ilk)
            ilk = ilk or eksen
            eksen.set_title(ad)
            self._cizelge_ciz(eksen, self._ornek_deneme(olcum, hata), oylar)
            eksen.tick_params(labelleft=sutun == 0)
        ilk.set_yticks(range(len(SATIRLAR)), SATIRLAR)
        ilk.set_ylim(len(SATIRLAR) - 0.5, -0.5)
        self._tablo_ciz(sekil.add_subplot(izgara[1, :]), olcum)
        isaretler = [
            Patch(color=MAVI, label="NORMAL (doğru)"),
            Patch(color=TURUNCU, label="Yanlış oy"),
            Patch(facecolor="white", edgecolor=IKINCIL_METIN, hatch="////", label="Oy gelmedi"),
            Line2D([], [], color=METIN, linestyle="--", linewidth=1.2, label="Hata"),
            Line2D([], [], color=METIN, linestyle=":", linewidth=1.6, label="Kopya yeniden başladı"),
        ]
        sekil.legend(handles=isaretler, loc="outside lower center", ncols=len(isaretler), fontsize=8)

    @staticmethod
    def _ornek_deneme(olcum: OlcumDosyasi, hata: str) -> dict[str, str] | None:
        adaylar = (s for s in olcum.satirlar if s["hata"] == hata and s["kopya"] == ORNEK_KOPYA)
        return next(adaylar, None)

    def _cizelge_ciz(self, eksen, deneme: dict[str, str] | None, oylar: OlcumDosyasi) -> None:
        eksen.grid(visible=False)
        eksen.set_xlabel("Hatadan sonra (s)")
        if deneme is None:
            return
        turlar = [s for s in oylar.satirlar if s["deneme"] == deneme["deneme"]]
        zamanlar = [int(tur["goreli_ms"]) / 1000 for tur in turlar]
        for tur, zaman in zip(turlar, zamanlar, strict=True):
            for yer, oy in enumerate((tur["oy1"], tur["oy2"], tur["oy3"])):
                self._kutu_ciz(eksen, yer, zaman, oy)
            self._kutu_ciz(eksen, KARAR_YERI, zaman, NORMAL if tur["karar"] == "NORMAL" else "?")
        eksen.axhline(KARAR_YERI - 0.5, color=IZGARA, linewidth=0.8)
        eksen.axvline(0, color=METIN, linestyle="--", linewidth=1.2)
        if deneme["kurtarma_ms"]:
            eksen.axvline(int(deneme["kurtarma_ms"]) / 1000, color=METIN, linestyle=":", linewidth=1.6)

    @staticmethod
    def _kutu_ciz(eksen, yer: int, zaman: float, oy: str) -> None:
        bicim = {"width": 0.3, "height": 0.6, "left": zaman - 0.15}
        if oy == OY_YOK:
            eksen.barh(yer, facecolor="white", edgecolor=IKINCIL_METIN, hatch="////", linewidth=0.8, **bicim)
        else:
            eksen.barh(yer, color=MAVI if oy == NORMAL else TURUNCU, **bicim)

    @staticmethod
    def _tablo_ciz(eksen, olcum: OlcumDosyasi) -> None:
        eksen.axis("off")
        satirlar = []
        for hata, ad in HATALAR:
            grup = [s for s in olcum.satirlar if s["hata"] == hata]
            maskelenen = sum(s["maskelendi"] == "1" for s in grup)
            uyusmaz = [int(s["uyusmaz_tur"]) for s in grup]
            kurtarma = [int(s["kurtarma_ms"]) for s in grup if s["kurtarma_ms"]]
            satirlar.append(
                [
                    ad,
                    f"{maskelenen}/{len(grup)}",
                    f"{statistics.median(uyusmaz):g}".replace(".", ",") if uyusmaz else "-",
                    f"{statistics.median(kurtarma):.0f} ms" if kurtarma else "gerekmez",
                ]
            )
        basliklar = ["Hata", "Maskelenen", "Uyuşmaz tur (medyan)", "Yeniden başlatma (medyan)"]
        tablo = eksen.table(
            cellText=satirlar,
            colLabels=basliklar,
            colWidths=(0.22, 0.18, 0.27, 0.33),
            loc="center",
            cellLoc="left",
            colLoc="left",
        )
        tablo.auto_set_font_size(False)
        tablo.set_fontsize(9)
        tablo.scale(1, 1.5)
        for (satir, _), hucre in tablo.get_celld().items():
            hucre.set_edgecolor(IZGARA)
            hucre.visible_edges = "B"
            hucre.set_text_props(color=IKINCIL_METIN if satir == 0 else METIN)
