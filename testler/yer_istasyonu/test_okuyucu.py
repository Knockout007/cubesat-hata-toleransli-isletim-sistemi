"""Arka plan okuyucunun sahte seri portla testleri. Pencere açılmaz."""

import time
import unittest

from PySide6.QtCore import QCoreApplication, QObject, QThread

from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import YerIstasyonu
from araclar.yer_istasyonu.gorunum.okuyucu import Okuyucu
from sahte_hat import ANAHTAR, SahteHat, cerceve

EN_UZUN_BEKLEME_S = 5.0


def olcum(numara: int) -> bytes:
    """Zaman alanı paketin numarası olan ölçüm; paketler böylece tanınır."""
    return cerceve(p.PaketTuru.FAYDALI_YUK, numara, numara.to_bytes(4, "little") + bytes(9))


class CanliHat(SahteHat):
    """Boşken gerçek port gibi bekler; istenirse paketler bitince kablo çekilmiş gibi davranır."""

    def __init__(self, parcalar=(), kopar: bool = False):
        super().__init__(parcalar)
        self._kopar = kopar

    @property
    def bosaldi(self) -> bool:
        return self.in_waiting == 0

    def read(self, size: int) -> bytes:
        if self.bosaldi:
            if self._kopar:
                raise OSError("kablo çekildi")
            time.sleep(0.001)
        return super().read(size)


class Alici(QObject):
    """Pencerenin yerini tutar: olayları ve geldikleri thread'i kaydeder."""

    def __init__(self):
        super().__init__()
        self.numaralar: list[int] = []
        self.threadler = set()
        self.kopmalar: list[str] = []

    def olaylari_al(self, olaylar) -> None:
        self.numaralar += [olay.icerik.zaman_ms for olay in olaylar]
        self.threadler.add(QThread.currentThread())

    def kopmayi_al(self, neden: str) -> None:
        self.kopmalar.append(neden)


class OkuyucuTesti(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.uygulama = QCoreApplication.instance() or QCoreApplication([])

    def baslat(self, hat: CanliHat) -> Okuyucu:
        self.alici = Alici()
        okuyucu = Okuyucu(YerIstasyonu(hat, ANAHTAR, hat.saat), hat)
        okuyucu.olaylar_geldi.connect(self.alici.olaylari_al)
        okuyucu.baglanti_koptu.connect(self.alici.kopmayi_al)
        self.addCleanup(okuyucu.durdur)
        okuyucu.start()
        return okuyucu

    def bekle(self, kosul, olaylari_isle: bool = True) -> None:
        bitis = time.monotonic() + EN_UZUN_BEKLEME_S
        while not kosul():
            self.assertLess(time.monotonic(), bitis, "beklenen durum oluşmadı")
            if olaylari_isle:
                self.uygulama.processEvents()
            time.sleep(0.001)

    def test_paketler_sirayla_pencerenin_threadine_gelir(self):
        self.baslat(CanliHat([olcum(1), olcum(2) + olcum(3)]))
        self.bekle(lambda: len(self.alici.numaralar) == 3)
        self.assertEqual(self.alici.numaralar, [1, 2, 3])
        self.assertEqual(self.alici.threadler, {self.uygulama.thread()})

    def test_pencere_mesgulken_okuma_surer_ve_paket_kaybolmaz(self):
        hat = CanliHat([olcum(n) for n in range(1, 201)])
        self.baslat(hat)
        self.bekle(lambda: hat.bosaldi, olaylari_isle=False)  # Pencere donmuş, thread okumayı sürdürüyor.
        self.assertEqual(self.alici.numaralar, [])
        self.bekle(lambda: len(self.alici.numaralar) == 200)
        self.assertEqual(self.alici.numaralar, list(range(1, 201)))

    def test_kablo_cekilince_neden_bildirilir_ve_port_kapanir(self):
        hat = CanliHat([olcum(1)], kopar=True)
        okuyucu = self.baslat(hat)
        self.bekle(lambda: self.alici.kopmalar)
        self.assertEqual(self.alici.kopmalar, ["kablo çekildi"])
        self.assertEqual(self.alici.numaralar, [1])  # Kopmadan önce gelen paket yine ulaşır.
        self.assertTrue(okuyucu.wait(1000))
        self.assertTrue(hat.kapandi)

    def test_durdurunca_port_kapanir_ve_kopma_sayilmaz(self):
        hat = CanliHat()
        okuyucu = self.baslat(hat)
        self.assertFalse(hat.kapandi)
        okuyucu.durdur()
        self.assertTrue(okuyucu.isFinished())
        self.assertTrue(hat.kapandi)
        self.uygulama.processEvents()
        self.assertEqual(self.alici.kopmalar, [])


if __name__ == "__main__":
    unittest.main()
