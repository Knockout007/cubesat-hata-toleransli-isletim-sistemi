"""Arayüzdeki bütün kartların ortak görünümü: açık zemin üstünde köşeli beyaz kart, siyah Arial yazı."""

from pathlib import Path

from PySide6.QtWidgets import QComboBox, QFrame, QLabel, QStyledItemDelegate

YAZI_TIPI = "Arial"
SIYAH = "#000000"
BEYAZ = "#ffffff"
PENCERE_ZEMINI = "#f3f3f3"  # Kartlar çerçeveyle değil, zeminden ayrılarak belli olur.
KENAR = "#e7e7e7"
VURGU_ZEMINI = "#d6e8fb"  # Yeni artan sayaç.
SECIM_ZEMINI = "#e6e6e6"  # Açılan listede üzerine gelinen satır ve kutuda seçilen yazı.
KART_ARASI = 14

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
