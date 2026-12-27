"""Pencereyi, okuyucuyu ve seri hattı birbirine bağlar. Gerçek port da sahte uydu da buradan açılır."""

import ctypes
import sys
from pathlib import Path

from PySide6.QtCore import Qt
from PySide6.QtGui import QFont, QIcon
from PySide6.QtWidgets import QApplication

from araclar.yer_istasyonu.cekirdek.seri_hat import Hat
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import YerIstasyonu
from araclar.yer_istasyonu.gorunum.kart import YAZI_TIPI
from araclar.yer_istasyonu.gorunum.okuyucu import Okuyucu
from araclar.yer_istasyonu.gorunum.pencere import AnaPencere

IKON = Path(__file__).with_name("ikon.svg")


def calistir(hat: Hat, anahtar: bytes, baglanti: str) -> int:
    """Pencere kapanana kadar sürer, sonra hattı kapatır. baglanti: pencerede yazacak port adı."""
    uygulama = QApplication.instance() or QApplication([])
    _gorev_cubugunda_ayir()
    uygulama.setWindowIcon(QIcon(str(IKON)))
    # Windows 11 stili seçili satıra mor çizgi, açılan listeye yuvarlak köşe ekler; Fusion ikisini de çizmez.
    uygulama.setStyle("Fusion")
    uygulama.setFont(QFont(YAZI_TIPI, 10))
    # Grafikler açık renk; Windows koyu temadaysa pencerenin geri kalanı onlara uymazdı.
    uygulama.styleHints().setColorScheme(Qt.ColorScheme.Light)
    pencere = AnaPencere(baglanti)
    okuyucu = Okuyucu(YerIstasyonu(hat, anahtar), hat)
    okuyucu.olaylar_geldi.connect(pencere.olaylari_al)
    okuyucu.baglanti_koptu.connect(pencere.baglanti_koptu)
    okuyucu.komut_sonuclandi.connect(pencere.komutlar.sonucu_yaz)
    okuyucu.senaryo_ilerledi.connect(pencere.komutlar.senaryoyu_goster)
    okuyucu.senaryo_bitti.connect(pencere.komutlar.senaryo_bitti)
    pencere.komutlar.komut_istendi.connect(okuyucu.komut_ver)
    pencere.komutlar.senaryo_istendi.connect(okuyucu.senaryoyu_baslat)
    pencere.komutlar.senaryo_durdurma_istendi.connect(okuyucu.senaryoyu_durdur)
    okuyucu.start()
    pencere.show()
    try:
        return uygulama.exec()
    finally:
        okuyucu.durdur()


def _gorev_cubugunda_ayir() -> None:
    """Windows yoksa pencereyi Python'un sayar ve görev çubuğunda onun ikonunu gösterir."""
    if sys.platform == "win32":
        ctypes.windll.shell32.SetCurrentProcessExplicitAppUserModelID("kupuydu.yer_istasyonu")
