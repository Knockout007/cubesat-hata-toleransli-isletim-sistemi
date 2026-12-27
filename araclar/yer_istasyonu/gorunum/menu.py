"""Pencerenin sayfalar değişse de yerinde kalan parçaları: soldaki menü ve alttaki bağlantı şeridi."""

from PySide6.QtCore import Signal
from PySide6.QtWidgets import QButtonGroup, QFrame, QHBoxLayout, QLabel, QPushButton, QVBoxLayout

from araclar.yer_istasyonu.gorunum.kart import KENAR, PENCERE_ZEMINI, SIYAH

MENU_GENISLIGI = 190
MENU_ZEMINI = "#dcdcdc"
UZERINDE_ZEMINI = "#e6e6e6"
BAGLI_ZEMINI = "#d5f2e3"
KOPUK_ZEMINI = "#fbd9d6"


class Menu(QFrame):
    """Seçili satır sayfanın zemin rengini alır ve klasör sekmesi gibi onunla birleşir."""

    secildi = Signal(int)  # Sayfanın eklenme sırası.

    def __init__(self) -> None:
        super().__init__()
        self.setFixedWidth(MENU_GENISLIGI)
        self.setStyleSheet(
            f"Menu {{ background: {MENU_ZEMINI}; border: none; }}"
            f"QPushButton {{ background: {MENU_ZEMINI}; color: {SIYAH}; font-size: 15px; text-align: left;"
            " padding: 13px 16px; border: none; }"
            f"QPushButton:hover {{ background: {UZERINDE_ZEMINI}; }}"
            f"QPushButton:checked {{ background: {PENCERE_ZEMINI}; font-weight: bold; }}"
        )
        self._dugmeler = QButtonGroup(self)  # Aynı anda tek düğme seçili kalır.
        self._dugmeler.idClicked.connect(self.secildi)
        self._duzen = QVBoxLayout(self)
        self._duzen.setContentsMargins(0, 14, 0, 14)
        self._duzen.setSpacing(0)
        self._duzen.addStretch()

    def ekle(self, ad: str) -> QPushButton:
        """İlk eklenen seçili başlar."""
        sira = len(self._dugmeler.buttons())
        dugme = QPushButton(ad)
        dugme.setCheckable(True)
        dugme.setChecked(sira == 0)
        self._dugmeler.addButton(dugme, sira)
        self._duzen.insertWidget(sira, dugme)
        return dugme


class BaglantiSeridi(QFrame):
    def __init__(self, baglanti: str):
        super().__init__()
        self.yazi = QLabel()
        self.yazi.setStyleSheet(f"font-size: 14px; color: {SIYAH};")
        duzen = QHBoxLayout(self)
        duzen.setContentsMargins(14, 8, 14, 8)
        duzen.addWidget(self.yazi)
        self._goster(f"Bağlı: {baglanti}", BAGLI_ZEMINI)

    def koptu(self, neden: str) -> None:
        self._goster(f"Bağlantı koptu: {neden}. Kabloyu takıp programı yeniden aç.", KOPUK_ZEMINI)

    def _goster(self, metin: str, zemin: str) -> None:
        self.yazi.setText(metin)
        self.setStyleSheet(f"BaglantiSeridi {{ background: {zemin}; border: none; border-top: 1px solid {KENAR}; }}")
