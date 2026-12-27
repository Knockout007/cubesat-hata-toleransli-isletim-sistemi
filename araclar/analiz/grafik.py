"""Rapor grafiklerinin ortak görünümü ve temel sınıfı."""

from abc import ABC, abstractmethod
from pathlib import Path

import matplotlib

matplotlib.use("Agg")  # Pencere açmadan dosyaya çizer.

import matplotlib.pyplot as plt  # noqa: E402

from araclar.analiz.olcum_dosyasi import OlcumDosyasi  # noqa: E402

# Renk körlüğünde de ayırt edilebilen palet. Bir renk bütün raporda hep aynı şeyi anlatır.
MAVI = "#257de0"
TURUNCU = "#f47230"
YESIL = "#00b894"
# Büyüklük sırası olan seriler (ör. artan hata oranı) için tek rengin açıktan koyuya tonları.
MAVI_TONLARI = ("#84b9f3", "#257de0", "#0e3d7e")

METIN = "#191919"
IKINCIL_METIN = "#666666"
IZGARA = "#e7e7e7"
EKSEN = "#c2c2c2"

COZUNURLUK_DPI = 200

STIL = {
    "font.family": "sans-serif",
    "font.sans-serif": ["Segoe UI", "DejaVu Sans"],
    "font.size": 10,
    "text.color": METIN,
    "axes.labelcolor": IKINCIL_METIN,
    "axes.edgecolor": EKSEN,
    "axes.linewidth": 0.8,
    "axes.grid": True,
    "axes.axisbelow": True,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "axes.titlesize": 10.5,
    "axes.titlelocation": "left",
    "grid.color": IZGARA,
    "grid.linewidth": 0.8,
    "xtick.color": EKSEN,
    "ytick.color": EKSEN,
    "xtick.labelcolor": IKINCIL_METIN,
    "ytick.labelcolor": IKINCIL_METIN,
    "lines.linewidth": 1.8,
    "lines.solid_capstyle": "round",
    "legend.frameon": False,
    "legend.labelcolor": IKINCIL_METIN,
    "figure.facecolor": "white",
}


def yuzde(oran: float) -> str:
    """0,0123 -> '%1,23'. Gereksiz sıfırlar atılır."""
    metin = f"{oran * 100:.6f}".rstrip("0").rstrip(".")
    return "%" + metin.replace(".", ",")


def binlik(sayi: int) -> str:
    """1234567 -> '1.234.567'."""
    return f"{sayi:,}".replace(",", ".")


def tablo_ciz(eksen, basliklar: list[str], satirlar: list[list[str]], genislikler: tuple[float, ...]) -> None:
    """Eksenin yerine, satırları ince çizgiyle ayrılmış bir tablo koyar."""
    eksen.axis("off")
    tablo = eksen.table(
        cellText=satirlar,
        colLabels=basliklar,
        colWidths=genislikler,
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


class Grafik(ABC):
    """Tek bir rapor grafiği veya tablosu: hangi ölçümden beslendiğini bilir ve kendini PNG olarak kaydeder."""

    kod: str
    kaynak: str
    ek_kaynaklar: tuple[str, ...] = ()  # Karşılaştırılan öteki ölçümler.
    baslik: str
    boyut_inc: tuple[float, float] = (6.8, 4.2)

    def eksik_olcumler(self, ham_klasor: Path) -> list[str]:
        return [ad for ad in (self.kaynak, *self.ek_kaynaklar) if not (ham_klasor / ad).exists()]

    def uret(self, ham_klasor: Path, cikti_klasoru: Path) -> Path:
        olcum = OlcumDosyasi(ham_klasor / self.kaynak)
        if not olcum.tekrar_uretilebilir:
            print(f"UYARI: {olcum.kimlik()} commit edilmemiş kodla ölçülmüş, rapora girmemeli.")

        with plt.rc_context(STIL):
            sekil = plt.figure(figsize=self.boyut_inc, layout="constrained")
            sekil.suptitle(self.baslik, x=0.01, ha="left", fontsize=12, fontweight="semibold")
            self.ciz(sekil, olcum)
            hedef = cikti_klasoru / f"{self.kod}.png"
            # Kaynak bilgisi dosyanın içine yazılır; grafik rapora kopyalansa da ölçümü bulunabilir.
            sekil.savefig(hedef, dpi=COZUNURLUK_DPI, metadata={"Description": olcum.kimlik()})
            plt.close(sekil)
        return hedef

    @abstractmethod
    def ciz(self, sekil, olcum: OlcumDosyasi) -> None:
        """Grafiği verilen şekle çizer."""
