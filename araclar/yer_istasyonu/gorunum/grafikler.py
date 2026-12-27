"""Canlı telemetri grafikleri: akım, gerilim, batarya ve sıcaklık. Yük renkleri rapordaki G8 grafiğiyle aynıdır."""

import math

import matplotlib
from matplotlib.backends.backend_qtagg import FigureCanvasQTAgg
from matplotlib.figure import Figure
from matplotlib.ticker import MaxNLocator, MultipleLocator
from PySide6.QtWidgets import QGridLayout, QVBoxLayout, QWidget

from araclar.analiz.g8_yorunge import YUKLER
from araclar.analiz.grafik import IKINCIL_METIN, MAVI, STIL
from araclar.senaryo.yorunge_deneyi import DUSUK_GUCE_GIRIS, GUVENLIYE_GIRIS
from araclar.yer_istasyonu.gorunum.gecmis import PENCERE_S, Seri, TelemetriGecmisi
from araclar.yer_istasyonu.gorunum.kart import KART_ARASI, SIYAH, YAZI_TIPI, Kart

YOK = "–"
YUK_CIZGILERI = tuple((ad, renk) for _, ad, renk in YUKLER)

# Rapor grafiklerinin görünümü; yazılar siyah Arial, başlıklar kalın. Gri yalnızca ızgarada ve yardımcı çizgilerde.
ARAYUZ_STILI = STIL | {
    "font.family": YAZI_TIPI,
    "text.color": SIYAH,
    "axes.labelcolor": SIYAH,
    "axes.titlesize": 11,
    "axes.titleweight": "bold",
    "legend.labelcolor": SIYAH,
}


def ondalik(deger: float, basamak: int = 1) -> str:
    return f"{deger:.{basamak}f}".replace(".", ",")


class GrafikKarti(Kart):
    """Tek bir grafik. Çizgiler bir kez kurulur, her çizimde yalnızca verileri değişir.

    cizgiler: her çizginin adı ve rengi. aralik: eksen en az bunu gösterir; yoksa küçük bir gürültü büyük görünürdü.
    """

    def __init__(
        self,
        seri: Seri,
        baslik: str,
        cizgiler: tuple[tuple[str, str], ...],
        aralik: tuple[float, float],
        basamak: int = 1,
    ):
        super().__init__()
        self._seri = seri
        self._adlar = [ad for ad, _ in cizgiler]
        self._aralik = aralik
        self._basamak = basamak
        with matplotlib.rc_context(ARAYUZ_STILI):
            sekil = Figure(layout="constrained")
            self.tuval = FigureCanvasQTAgg(sekil)
            self.eksen = sekil.subplots()
            self._ekseni_kur(baslik)
            self._cizgiler = [self.eksen.plot([], [], color=renk, label=ad)[0] for ad, renk in cizgiler]
            # Güncel değerler renklerin adının yanında yazar.
            gosterge = self.eksen.legend(
                loc="lower left",
                bbox_to_anchor=(0, 1),
                ncols=len(cizgiler),
                fontsize=10,
                borderaxespad=0,
                borderpad=0.6,
                handlelength=1.2,
            )
            self.etiketler = gosterge.get_texts()
        duzen = QVBoxLayout(self)
        duzen.setContentsMargins(12, 10, 12, 8)
        duzen.addWidget(self.tuval)

    def _ekseni_kur(self, baslik: str) -> None:
        self.eksen.set_title(f"{baslik}:", pad=26)
        self.eksen.set_xlabel("Saniye (0: şimdi)")
        # Sonradan eklenen eksen sayıları da aynı görünümde olsun.
        self.eksen.tick_params(labelfontfamily=YAZI_TIPI, labelcolor=SIYAH)
        self.eksen.set_xlim(-PENCERE_S, 0)
        self.eksen.xaxis.set_major_locator(MultipleLocator(30))
        if self._basamak == 0:
            self.eksen.yaxis.set_major_locator(MaxNLocator(nbins=6, integer=True))
        self.eksen.yaxis.set_major_formatter(lambda deger, _: f"{deger:g}".replace(".", ","))

    def esik_ciz(self, deger: float, ad: str) -> None:
        with matplotlib.rc_context(ARAYUZ_STILI):
            self.eksen.axhline(deger, color=IKINCIL_METIN, linestyle="--", linewidth=1)
            self.eksen.annotate(
                ad,
                (0, deger),
                xycoords=("axes fraction", "data"),
                xytext=(3, 3),
                textcoords="offset points",
                fontsize=9,
            )

    def ciz(self, simdi: float) -> None:
        zamanlar = self._seri.zamanlar(simdi)
        gorunen = list(self._aralik)
        for sira, cizgi in enumerate(self._cizgiler):
            sutun = self._seri.sutun(sira)
            cizgi.set_data(zamanlar, sutun)
            gorunen += [deger for deger in sutun if not math.isnan(deger)]
        en_az, en_cok = min(gorunen), max(gorunen)
        pay = (en_cok - en_az) * 0.05  # Çizgi kenara yapışmasın.
        self.eksen.set_ylim(en_az - pay, en_cok + pay)

        son = self._seri.son(simdi)
        for sira, etiket in enumerate(self.etiketler):
            deger = YOK if son is None else ondalik(son[sira], self._basamak)
            etiket.set_text(f"{self._adlar[sira]} {deger}")
        self.tuval.draw_idle()


class GrafikPaneli(QWidget):
    def __init__(self, gecmis: TelemetriGecmisi):
        super().__init__()
        self.akim = GrafikKarti(gecmis.akim_ma, "Akım (mA)", YUK_CIZGILERI, (0, 8))
        self.gerilim = GrafikKarti(gecmis.gerilim_v, "Gerilim (V)", YUK_CIZGILERI, (3.0, 3.6), basamak=2)
        self.batarya = GrafikKarti(gecmis.batarya_yuzde, "Simüle batarya (%)", (("Doluluk", MAVI),), (0, 100))
        self.sicaklik = GrafikKarti(gecmis.sicaklik_c, "Sıcaklık (°C)", (("Sensör", MAVI),), (20, 30))
        self.batarya.esik_ciz(DUSUK_GUCE_GIRIS / 10, "düşük güce giriş")
        self.batarya.esik_ciz(GUVENLIYE_GIRIS / 10, "güvenli moda giriş")
        self.kartlar = (self.akim, self.gerilim, self.batarya, self.sicaklik)

        duzen = QGridLayout(self)
        duzen.setContentsMargins(0, 0, 0, 0)
        duzen.setSpacing(KART_ARASI)
        for sira, kart in enumerate(self.kartlar):
            duzen.addWidget(kart, *divmod(sira, 2))

    def ciz(self, simdi: float) -> None:
        for kart in self.kartlar:
            kart.ciz(simdi)
