"""Arayüzdeki bütün kartların ortak görünümü: açık zemin üstünde köşeli beyaz kart, siyah Arial yazı."""

import time
from pathlib import Path

from PySide6.QtCore import Qt
from PySide6.QtWidgets import (
    QComboBox,
    QFrame,
    QHBoxLayout,
    QLabel,
    QListWidget,
    QStyledItemDelegate,
    QVBoxLayout,
    QWidget,
)

YAZI_TIPI = "Arial"
SIYAH = "#000000"
BEYAZ = "#ffffff"
PENCERE_ZEMINI = "#f3f3f3"  # Kartlar çerçeveyle değil, zeminden ayrılarak belli olur.
KENAR = "#e7e7e7"
VURGU_ZEMINI = "#d6e8fb"  # Yeni artan sayaç.
SECIM_ZEMINI = "#e6e6e6"  # Açılan listede üzerine gelinen satır ve kutuda seçilen yazı.
KART_ARASI = 14
EN_COK_KAYIT = 100

# Kutunun kenarlığı değişince Qt kendi okunu çizmez.
ASAGI_OK = Path(__file__).with_name("asagi_ok.svg").as_posix()

# Kartların içindeki düğme, kutu ve listeler; köşeli ve düz.
# combobox-popup 0: liste kutunun üstüne binmez, altında açılır.
DENETIM_STILI = f"""
QLabel, QPushButton, QComboBox, QSpinBox, QListWidget, QComboBox QAbstractItemView {{ font-size: 13px; color: {SIYAH}; }}
QPushButton {{ background: {PENCERE_ZEMINI}; border: 1px solid #b5b5b5; padding: 7px 4px; }}
QPushButton:hover {{ background: #e6e6e6; }}
QPushButton:pressed {{ background: #d0d0d0; }}
QPushButton:disabled, QComboBox:disabled, QSpinBox:disabled {{ color: #9a9a9a; border-color: {KENAR}; }}
QComboBox, QSpinBox {{ background: {BEYAZ}; border: 1px solid #b5b5b5; padding: 5px 6px; }}
QSpinBox {{ selection-background-color: {SECIM_ZEMINI}; selection-color: {SIYAH}; }}
QComboBox {{ combobox-popup: 0; }}
QComboBox::drop-down {{ border: none; width: 22px; }}
QComboBox::down-arrow {{ image: url("{ASAGI_OK}"); width: 10px; height: 10px; }}
QComboBox QAbstractItemView {{ background: {BEYAZ}; border: 1px solid #b5b5b5; outline: none; }}
QComboBox QAbstractItemView::item {{ padding: 6px; border: none; color: {SIYAH}; }}
QComboBox QAbstractItemView::item:selected {{ background: {SECIM_ZEMINI}; color: {SIYAH}; }}
QListWidget {{ background: {BEYAZ}; border: none; }}
QListWidget::item {{ padding: 3px 0; }}
"""


class _SeciliyiKalinYaz(QStyledItemDelegate):
    """Listedeki seçili satır, menüdeki gibi kalın yazıyla belli olur."""

    def initStyleOption(self, secenek, indeks) -> None:
        super().initStyleOption(secenek, indeks)
        secenek.font.setBold(indeks.row() == self.parent().currentIndex())


class SecimKutusu(QComboBox):
    def __init__(self) -> None:
        super().__init__()
        self.setItemDelegate(_SeciliyiKalinYaz(self))


def baslik_yap(baslik: str) -> QLabel:
    etiket = QLabel(f"{baslik}:")
    etiket.setStyleSheet(f"font-size: 14px; font-weight: bold; color: {SIYAH};")
    return etiket


class Kart(QFrame):
    def __init__(self) -> None:
        super().__init__()
        self.zemini_boya(BEYAZ)

    def zemini_boya(self, renk: str) -> None:
        # "Kart" seçicisi çerçeveyi yalnızca karta verir; yoksa içindeki yazılar da çerçevelenirdi.
        self.setStyleSheet(f"Kart {{ background: {renk}; border: 1px solid {KENAR}; }}")


class KontrolKarti(Kart):
    """Başlığın altında etiketli satırlar; satırlar üstte toplanır."""

    def __init__(self, baslik: str):
        super().__init__()
        self.setStyleSheet(self.styleSheet() + DENETIM_STILI)
        self._duzen = QVBoxLayout(self)
        self._duzen.setContentsMargins(14, 10, 14, 14)
        self._duzen.setSpacing(8)
        self._duzen.addWidget(baslik_yap(baslik))
        self._duzen.addStretch()

    def satir(self, etiket: str | None, *parcalar: QWidget) -> None:
        satir = QHBoxLayout()
        satir.setSpacing(6)
        if etiket is not None:
            yazi = QLabel(etiket)
            yazi.setFixedWidth(62)
            satir.addWidget(yazi)
        for parca in parcalar:
            satir.addWidget(parca, stretch=1)
        self._duzen.insertLayout(self._duzen.count() - 1, satir)


class KayitKarti(Kart):
    """Saatiyle birlikte yazılan sonuçlar; en yenisi üsttedir."""

    def __init__(self, baslik: str):
        super().__init__()
        self.setStyleSheet(self.styleSheet() + DENETIM_STILI)
        self.liste = QListWidget()
        self.liste.setSelectionMode(QListWidget.SelectionMode.NoSelection)  # Yalnızca okunur.
        self.liste.setFocusPolicy(Qt.FocusPolicy.NoFocus)
        duzen = QVBoxLayout(self)
        duzen.setContentsMargins(14, 10, 14, 14)
        duzen.addWidget(baslik_yap(baslik))
        duzen.addWidget(self.liste)

    def ekle(self, metin: str) -> None:
        self.liste.insertItem(0, f"{time.strftime('%H:%M:%S')}  {metin}")
        self.liste.takeItem(EN_COK_KAYIT)
