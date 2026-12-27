"""Seri portu arayüzden ayrı bir thread'de okur (K-014).

Port okunurken program bekler. Bu iş pencerenin thread'inde yapılsaydı pencere donar, pencere meşgulken de paket kaçardı.
"""

from PySide6.QtCore import QThread, Signal

from araclar.yer_istasyonu.cekirdek.seri_hat import Hat
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import YerIstasyonu


class Okuyucu(QThread):
    """Başladıktan sonra portun tek sahibidir; istasyonu ve hattı başka thread kullanmaz.

    Sinyaller, alıcının thread'indeki olay kuyruğuna girer. Kilit gerekmez, pencere meşgulse olaylar sırada bekler.
    """

    olaylar_geldi = Signal(list)  # list[Olay], geliş sırasıyla. Hiç boş olmaz.
    baglanti_koptu = Signal(str)  # Nedeni. durdur() ile kapanınca gönderilmez.

    def __init__(self, istasyon: YerIstasyonu, hat: Hat):
        super().__init__()
        self._istasyon = istasyon
        self._hat = hat

    def run(self) -> None:
        """Yeni thread'de çalışan döngü. Doğrudan çağrılmaz, start() başlatır."""
        try:
            while not self.isInterruptionRequested():
                if olaylar := self._istasyon.oku():
                    self.olaylar_geldi.emit(olaylar)
        except OSError as neden:  # Kablo çekildi; pyserial'ın hataları da bu türdendir.
            self.baglanti_koptu.emit(str(neden))
        finally:
            self._hat.close()

    def durdur(self) -> None:
        """Döngüyü bitirir ve portun kapanmasını bekler. Çalışan bir QThread silinirse Qt programı çökertir."""
        self.requestInterruption()
        self.wait()
