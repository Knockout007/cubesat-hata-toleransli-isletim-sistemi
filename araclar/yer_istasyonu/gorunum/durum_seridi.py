"""Pencerenin üstündeki durum kartları: güç modu, batarya, yörünge, faydalı yük ve uydu saati."""

from PySide6.QtWidgets import QHBoxLayout, QLabel, QProgressBar, QVBoxLayout, QWidget

from araclar.analiz.grafik import MAVI
from araclar.yer_istasyonu.cekirdek.paket import Durum, GucModu
from araclar.yer_istasyonu.gorunum.grafikler import YOK, ondalik
from araclar.yer_istasyonu.gorunum.kart import KART_ARASI, KENAR, SIYAH, Kart

# Ad ve zemin rengi. Durum yalnızca renkle değil, yazıyla da anlatılır.
MOD_GORUNUMU = {
    GucModu.NORMAL: ("NORMAL", "#d5f2e3"),
    GucModu.DUSUK_GUC: ("DÜŞÜK GÜÇ", "#ffe7b8"),
    GucModu.GUVENLI: ("GÜVENLİ MOD", "#fbd9d6"),
}
VERI_YOK_GORUNUMU = ("VERİ YOK", "#e4e4e4")


class DurumKarti(Kart):
    """Üstte kalın başlık, altta değer."""

    def __init__(self, baslik: str):
        super().__init__()
        self.baslik = QLabel(f"{baslik}:")
        self.baslik.setStyleSheet(f"font-size: 14px; font-weight: bold; color: {SIYAH};")
        self.deger = QLabel(YOK)
        self.deger.setStyleSheet(f"font-size: 20px; font-weight: normal; color: {SIYAH};")
        duzen = QVBoxLayout(self)
        duzen.setContentsMargins(14, 10, 14, 10)
        duzen.setSpacing(4)
        duzen.addWidget(self.baslik)
        duzen.addWidget(self.deger)


class ModKarti(DurumKarti):
    """Kartın zemini moda göre renklenir; uzaktan bakınca ilk bu görülür."""

    def __init__(self) -> None:
        super().__init__("Güç modu")
        self.goster(None)

    def goster(self, mod: GucModu | None) -> None:
        ad, zemin = VERI_YOK_GORUNUMU if mod is None else MOD_GORUNUMU[mod]
        self.deger.setText(ad)
        self.zemini_boya(zemin)


class BataryaKarti(DurumKarti):
    """Değerin sağında doluluk çubuğu."""

    def __init__(self) -> None:
        super().__init__("Simüle batarya")
        self.cubuk = QProgressBar()
        self.cubuk.setRange(0, 1000)
        self.cubuk.setTextVisible(False)
        self.cubuk.setFixedHeight(8)
        self.cubuk.setStyleSheet(
            f"QProgressBar {{ background: {KENAR}; border: none; }}"
            f"QProgressBar::chunk {{ background: {MAVI}; }}"
        )
        satir = QHBoxLayout()
        satir.setSpacing(12)
        satir.addWidget(self.deger)
        satir.addWidget(self.cubuk, stretch=1)
        self.layout().addLayout(satir)

    def goster(self, doluluk_binde: int | None) -> None:
        self.deger.setText(YOK if doluluk_binde is None else f"%{ondalik(doluluk_binde / 10)}")
        self.cubuk.setValue(doluluk_binde or 0)


class DurumSeridi(QWidget):
    def __init__(self) -> None:
        super().__init__()
        self.mod = ModKarti()
        self.batarya = BataryaKarti()
        self.yorunge = DurumKarti("Yörünge")
        self.faydali_yuk = DurumKarti("Faydalı yük")
        self.saat = DurumKarti("Uydu saati")
        duzen = QHBoxLayout(self)
        duzen.setContentsMargins(0, 0, 0, 0)
        duzen.setSpacing(KART_ARASI)
        for kart, pay in ((self.mod, 3), (self.batarya, 4), (self.yorunge, 2), (self.faydali_yuk, 2), (self.saat, 2)):
            duzen.addWidget(kart, stretch=pay)

    def yenile(self, durum: Durum | None) -> None:
        """durum None ise güncel telemetri yoktur; eski değerler gösterilmez."""
        if durum is None:
            self.mod.goster(None)
            self.batarya.goster(None)
            for kart in (self.yorunge, self.faydali_yuk, self.saat):
                kart.deger.setText(YOK)
            return
        self.mod.goster(durum.mod)
        self.batarya.goster(durum.doluluk_binde)
        self.yorunge.deger.setText("Güneşte" if durum.guneste else "Gölgede")
        self.faydali_yuk.deger.setText("Açık" if durum.faydali_yuk_acik else "Kapalı")
        self.saat.deger.setText(_sureyi_yaz(durum.zaman_ms // 1000))


def _sureyi_yaz(saniye: int) -> str:
    """Kartın açılışından beri geçen süre, ör. 1:02:05."""
    return f"{saniye // 3600}:{saniye // 60 % 60:02}:{saniye % 60:02}"
