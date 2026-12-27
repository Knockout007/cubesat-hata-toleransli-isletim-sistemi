"""Yer istasyonunun ana penceresi: üstte uydunun durumu, altta canlı grafikler."""

import time
from collections.abc import Callable

from PySide6.QtCore import QTimer
from PySide6.QtWidgets import QMainWindow, QVBoxLayout, QWidget

from araclar.yer_istasyonu.cekirdek.yer_istasyonu import Olay
from araclar.yer_istasyonu.gorunum.durum_seridi import DurumSeridi
from araclar.yer_istasyonu.gorunum.gecmis import TelemetriGecmisi
from araclar.yer_istasyonu.gorunum.grafikler import GrafikPaneli
from araclar.yer_istasyonu.gorunum.kart import KART_ARASI, PENCERE_ZEMINI, SIYAH

YENILEME_MS = 1000


class AnaPencere(QMainWindow):
    def __init__(self, baglanti: str, saat: Callable[[], float] = time.monotonic):
        """saat, olayların `an` alanıyla aynı saat olmalıdır."""
        super().__init__()
        self._saat = saat
        self._gecmis = TelemetriGecmisi()
        self.serit = DurumSeridi()
        self.grafikler = GrafikPaneli(self._gecmis)

        govde = QWidget()
        duzen = QVBoxLayout(govde)
        duzen.setContentsMargins(KART_ARASI, KART_ARASI, KART_ARASI, KART_ARASI)
        duzen.setSpacing(KART_ARASI)
        duzen.addWidget(self.serit)
        duzen.addWidget(self.grafikler, stretch=1)
        self.setCentralWidget(govde)
        self.setWindowTitle("Küp Uydu Yer İstasyonu")
        self.resize(1200, 820)
        self.setStyleSheet(f"QMainWindow, QStatusBar {{ background: {PENCERE_ZEMINI}; color: {SIYAH}; }}")
        self.statusBar().setSizeGripEnabled(False)
        self.statusBar().showMessage(f"Bağlı: {baglanti}")

        # Paket geldikçe değil saniyede bir çizilir; birikmiş paketler pencereyi kilitlemez.
        self.zamanlayici = QTimer(self)
        self.zamanlayici.timeout.connect(self.yenile)
        self.zamanlayici.start(YENILEME_MS)
        self.yenile()

    def olaylari_al(self, olaylar: list[Olay]) -> None:
        for olay in olaylar:
            self._gecmis.ekle(olay.an, olay.icerik)

    def baglanti_koptu(self, neden: str) -> None:
        self.statusBar().showMessage(f"Bağlantı koptu: {neden}. Kabloyu takıp programı yeniden aç.")

    def yenile(self) -> None:
        simdi = self._saat()
        self.serit.yenile(self._gecmis.durum(simdi))
        self.grafikler.yenile(simdi)
