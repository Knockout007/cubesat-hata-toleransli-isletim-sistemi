"""Yer istasyonunun ana penceresi.

Durum kartları, menü ve bağlantı şeridi hep görünür; ortadaki sayfa menüden seçilir (K-046).
"""

import time
from collections.abc import Callable

from PySide6.QtCore import QTimer
from PySide6.QtWidgets import QGridLayout, QMainWindow, QStackedWidget, QVBoxLayout, QWidget

from araclar.yer_istasyonu.cekirdek.yer_istasyonu import LogSatiri, Olay
from araclar.yer_istasyonu.gorunum.durum_seridi import DurumSeridi
from araclar.yer_istasyonu.gorunum.ek_koruma import EkKoruma
from araclar.yer_istasyonu.gorunum.gecmis import TelemetriGecmisi
from araclar.yer_istasyonu.gorunum.grafikler import GrafikPaneli
from araclar.yer_istasyonu.gorunum.guvenlik_paneli import GuvenlikPaneli
from araclar.yer_istasyonu.gorunum.hata_paneli import HataPaneli
from araclar.yer_istasyonu.gorunum.hata_sayaclari import HataSayaclari
from araclar.yer_istasyonu.gorunum.kart import KART_ARASI, PENCERE_ZEMINI
from araclar.yer_istasyonu.gorunum.komut_paneli import KomutPaneli
from araclar.yer_istasyonu.gorunum.menu import BaglantiSeridi, Menu

YENILEME_MS = 1000


class AnaPencere(QMainWindow):
    def __init__(self, baglanti: str, saat: Callable[[], float] = time.monotonic):
        """saat, olayların `an` alanıyla aynı saat olmalıdır."""
        super().__init__()
        self._saat = saat
        self._gecmis = TelemetriGecmisi()
        self._sayaclar = HataSayaclari()
        self._ek_koruma = EkKoruma()
        self.serit = DurumSeridi()
        self.grafikler = GrafikPaneli(self._gecmis)
        self.hatalar = HataPaneli()
        self.komutlar = KomutPaneli(self.hatalar.bellek, self.hatalar.gorev)
        self.guvenlik = GuvenlikPaneli()
        self.menu = Menu()
        self.sayfalar = QStackedWidget()
        self.baglanti = BaglantiSeridi(baglanti)
        self._yerlestir()
        self._sayfa_ekle("Telemetri", self.grafikler)
        self._sayfa_ekle("Hata Toleransı", self.hatalar)
        self._sayfa_ekle("Komutlar", self.komutlar)
        self._sayfa_ekle("Güvenlik", self.guvenlik)
        self.menu.secildi.connect(self._sayfayi_ac)

        # Paket geldikçe değil saniyede bir çizilir; birikmiş paketler pencereyi kilitlemez.
        self.zamanlayici = QTimer(self)
        self.zamanlayici.timeout.connect(self.yenile)
        self.zamanlayici.start(YENILEME_MS)
        self.yenile()

    def olaylari_al(self, olaylar: list[Olay]) -> None:
        for olay in olaylar:
            self.guvenlik.olayi_al(olay)
            self._ek_koruma.isle(olay.icerik)
            if isinstance(olay.icerik, LogSatiri):
                self._sayaclar.isle(olay.icerik.metin)
            else:
                self._gecmis.ekle(olay.an, olay.icerik)

    def baglanti_koptu(self, neden: str) -> None:
        self.baglanti.koptu(neden)
        self.komutlar.baglanti_koptu()
        self.guvenlik.baglanti_koptu()

    def yenile(self) -> None:
        simdi = self._saat()
        self.serit.yenile(self._gecmis.durum(simdi))
        self.hatalar.guncelle(self._sayaclar.ozet(), self._ek_koruma, simdi)
        self.guvenlik.guncelle(simdi)
        # Çizim en pahalı iş; görünmeyen sayfanın grafikleri boşuna çizilmez.
        self.sayfalar.currentWidget().ciz(simdi)

    def _yerlestir(self) -> None:
        icerik = QVBoxLayout()
        icerik.setContentsMargins(KART_ARASI, KART_ARASI, KART_ARASI, KART_ARASI)
        icerik.setSpacing(KART_ARASI)
        icerik.addWidget(self.serit)
        icerik.addWidget(self.sayfalar, stretch=1)

        govde = QWidget()
        duzen = QGridLayout(govde)
        duzen.setContentsMargins(0, 0, 0, 0)
        duzen.setSpacing(0)
        duzen.addWidget(self.menu, 0, 0)
        duzen.addLayout(icerik, 0, 1)
        duzen.addWidget(self.baglanti, 1, 0, 1, 2)
        duzen.setRowStretch(0, 1)
        duzen.setColumnStretch(1, 1)
        self.setCentralWidget(govde)
        self.setWindowTitle("Küp Uydu Yer İstasyonu")
        self.resize(1300, 860)
        self.setStyleSheet(f"QMainWindow {{ background: {PENCERE_ZEMINI}; }}")

    def _sayfa_ekle(self, ad: str, sayfa: QWidget) -> None:
        """Sayfanın ciz(simdi) metodu olmalıdır."""
        self.menu.ekle(ad)
        self.sayfalar.addWidget(sayfa)

    def _sayfayi_ac(self, sira: int) -> None:
        self.sayfalar.setCurrentIndex(sira)
        self.sayfalar.currentWidget().ciz(self._saat())  # Sonraki yenilemeye kadar eski çizim görünmesin.
