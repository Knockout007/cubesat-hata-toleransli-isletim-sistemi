"""Arayüzdeki bütün kartların ortak görünümü: açık zemin üstünde köşeli beyaz kart, siyah Arial yazı."""

from PySide6.QtWidgets import QFrame

YAZI_TIPI = "Arial"
SIYAH = "#000000"
BEYAZ = "#ffffff"
PENCERE_ZEMINI = "#f3f3f3"  # Kartlar çerçeveyle değil, zeminden ayrılarak belli olur.
KENAR = "#e7e7e7"
VURGU_ZEMINI = "#d6e8fb"  # Yeni artan sayaç.
KART_ARASI = 14


class Kart(QFrame):
    def __init__(self) -> None:
        super().__init__()
        self.zemini_boya(BEYAZ)

    def zemini_boya(self, renk: str) -> None:
        # "Kart" seçicisi çerçeveyi yalnızca karta verir; yoksa içindeki yazılar da çerçevelenirdi.
        self.setStyleSheet(f"Kart {{ background: {renk}; border: 1px solid {KENAR}; }}")
