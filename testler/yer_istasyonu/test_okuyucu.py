"""Arka plan okuyucunun sahte seri portla testleri. Pencere açılmaz."""

import time
import unittest

from PySide6.QtCore import QObject, QThread

from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import LogSatiri, YerIstasyonu
from araclar.yer_istasyonu.gorunum.aradaki_hat import AradakiHat
from araclar.yer_istasyonu.gorunum.okuyucu import Okuyucu
from araclar.yer_istasyonu.gorunum.saldiri_denemesi import HatOzeti, Karar, Yon
from testler.analiz.sahte_uydu import SahteUydu
from qt_ortami import UYGULAMA
from sahte_hat import ANAHTAR, SahteHat, cerceve

EN_UZUN_BEKLEME_S = 5.0


def olcum(numara: int) -> bytes:
    """Zaman alanı paketin numarası olan ölçüm; paketler böylece tanınır."""
    return cerceve(p.PaketTuru.FAYDALI_YUK, numara, numara.to_bytes(4, "little") + bytes(9))


class CanliHat(SahteHat):
    """Boşken gerçek port gibi bekler; istenirse paketler bitince kablo çekilmiş gibi davranır."""

    def __init__(self, parcalar=(), kopar: bool = False, yutulan_komut: int = 0):
        super().__init__(parcalar, yutulan_komut)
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


class HizliUydu(SahteUydu):
    """Boşta dönerken işlemciyi pencereye de bırakır."""

    def read(self, size: int) -> bytes:
        time.sleep(0.0002)
        return super().read(size)


class Alici(QObject):
    """Pencerenin yerini tutar: olayları ve geldikleri thread'i kaydeder."""

    def __init__(self):
        super().__init__()
        self.numaralar: list[int] = []
        self.threadler = set()
        self.kopmalar: list[str] = []
        self.sonuclar: list[tuple[str, object]] = []
        self.konumlar: list[tuple[int, float]] = []
        self.senaryo_sonu: list[str] = []
        self.ozetler: list[HatOzeti] = []
        self.kararlar: list[tuple[Yon, Karar]] = []
        self.loglar: list[str] = []
        self.durumlar: list[p.Durum] = []

    def olaylari_al(self, olaylar) -> None:
        icerikler = [olay.icerik for olay in olaylar]
        self.numaralar += [i.zaman_ms for i in icerikler if isinstance(i, p.FaydaliYukOlcumu)]
        self.loglar += [i.metin for i in icerikler if isinstance(i, LogSatiri)]
        self.durumlar += [i for i in icerikler if isinstance(i, p.Durum)]
        self.threadler.add(QThread.currentThread())

    def sonucu_al(self, ad: str, sonuc) -> None:
        self.sonuclar.append((ad, sonuc))

    def konumu_al(self, yorunge: int, saniye: float) -> None:
        self.konumlar.append((yorunge, saniye))

    def senaryo_sonunu_al(self, sonuc: str) -> None:
        self.senaryo_sonu.append(sonuc)

    def ozeti_al(self, ozet: HatOzeti) -> None:
        self.ozetler.append(ozet)

    def karari_al(self, yon: Yon, karar: Karar) -> None:
        self.kararlar.append((yon, karar))

    def kopmayi_al(self, neden: str) -> None:
        self.kopmalar.append(neden)


class OkuyucuDuzenegi(unittest.TestCase):
    def baslat(self, hat, once=lambda okuyucu: None) -> Okuyucu:
        """once: thread başlamadan verilecek istekler."""
        self.alici = Alici()
        aradaki = AradakiHat(hat)
        okuyucu = Okuyucu(YerIstasyonu(aradaki, ANAHTAR, hat.saat), aradaki)
        okuyucu.hat_ozetlendi.connect(self.alici.ozeti_al)
        okuyucu.saldiri_sonuclandi.connect(self.alici.karari_al)
        okuyucu.olaylar_geldi.connect(self.alici.olaylari_al)
        okuyucu.baglanti_koptu.connect(self.alici.kopmayi_al)
        okuyucu.komut_sonuclandi.connect(self.alici.sonucu_al)
        okuyucu.senaryo_ilerledi.connect(self.alici.konumu_al)
        okuyucu.senaryo_bitti.connect(self.alici.senaryo_sonunu_al)
        self.addCleanup(okuyucu.durdur)
        once(okuyucu)
        okuyucu.start()
        return okuyucu

    def bekle(self, kosul, olaylari_isle: bool = True) -> None:
        bitis = time.monotonic() + EN_UZUN_BEKLEME_S
        while not kosul():
            self.assertLess(time.monotonic(), bitis, "beklenen durum oluşmadı")
            if olaylari_isle:
                UYGULAMA.processEvents()
            time.sleep(0.001)


class OkuyucuTesti(OkuyucuDuzenegi):
    def test_paketler_sirayla_pencerenin_threadine_gelir(self):
        self.baslat(CanliHat([olcum(1), olcum(2) + olcum(3)]))
        self.bekle(lambda: len(self.alici.numaralar) == 3)
        self.assertEqual(self.alici.numaralar, [1, 2, 3])
        self.assertEqual(self.alici.threadler, {UYGULAMA.thread()})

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
        UYGULAMA.processEvents()
        self.assertEqual(self.alici.kopmalar, [])

    def test_komut_karta_ulasir_ve_sonucu_bildirilir(self):
        hat = CanliHat([olcum(1)])
        okuyucu = self.baslat(hat)
        okuyucu.komut_ver("yükü aç", p.faydali_yuku_ac(True))
        self.bekle(lambda: self.alici.sonuclar)
        self.assertEqual(self.alici.sonuclar, [("yükü aç", p.Sonuc.BASARILI)])
        self.assertEqual([(k.tur, k.yuk) for k in hat.gelen], [(p.PaketTuru.FAYDALI_YUKU_AC, b"\x01")])
        # Cevap beklenirken gelen ölçüm kaybolmaz, sonuçtan hemen sonraki okumada ulaşır.
        self.bekle(lambda: self.alici.numaralar == [1])

    def test_cevapsiz_komut_bildirilir(self):
        okuyucu = self.baslat(CanliHat([olcum(1)], yutulan_komut=1))
        okuyucu.komut_ver("döngü", p.hata_enjekte_et("hata dongu"))
        self.bekle(lambda: self.alici.sonuclar)
        self.assertEqual(self.alici.sonuclar, [("döngü", None)])


class SenaryoTesti(OkuyucuDuzenegi):
    """Sahte uydunun saati sanaldır; 90 saniyelik yörünge hemen biter."""

    def test_senaryo_telemetriyi_ve_hatalari_pencereye_ulastirir(self):
        self.baslat(HizliUydu(), once=lambda o: o.senaryoyu_baslat(1, 7))
        self.bekle(lambda: self.alici.senaryo_sonu)
        self.assertEqual(self.alici.senaryo_sonu, ["Tamamlandı"])
        self.assertGreater(len(self.alici.konumlar), 80)
        self.assertGreater(sum(satir.startswith("[seu] ecc") for satir in self.alici.loglar), 40)
        self.assertEqual({durum.guneste for durum in self.alici.durumlar}, {True, False})

    def test_senaryo_surerken_komut_verilir(self):
        def istekler(okuyucu):
            okuyucu.senaryoyu_baslat(1, 7)
            okuyucu.komut_ver("döngü", p.hata_enjekte_et("hata dongu"))

        self.baslat(HizliUydu(), once=istekler)
        self.bekle(lambda: self.alici.senaryo_sonu)
        self.assertEqual(self.alici.sonuclar, [("döngü", p.Sonuc.BASARILI)])
        self.assertEqual(self.alici.senaryo_sonu, ["Tamamlandı"])

    def test_durdurulan_senaryo_hatalari_kapatir_ve_gunese_alir(self):
        uydu = HizliUydu()

        def istekler(okuyucu):
            okuyucu.senaryoyu_baslat(40, 7)
            okuyucu.senaryoyu_durdur()

        self.baslat(uydu, once=istekler)
        self.bekle(lambda: self.alici.senaryo_sonu)
        self.assertEqual(self.alici.senaryo_sonu, ["Durduruldu"])
        self.assertEqual([m for _, m in uydu.enjeksiyonlar[-4:]], ["seu ecc 0", "mbu ecc 0", "seu tmr 0", "mbu tmr 0"])
        self.bekle(lambda: self.alici.durumlar and self.alici.durumlar[-1].guneste)

    def test_senaryo_surerken_pencere_kapanabilir(self):
        okuyucu = self.baslat(HizliUydu(), once=lambda o: o.senaryoyu_baslat(40, 7))
        self.bekle(lambda: self.alici.konumlar)
        okuyucu.durdur()
        self.assertTrue(okuyucu.isFinished())


class SaldiriTesti(OkuyucuDuzenegi):
    def dene(self, uydu, yon: Yon) -> Okuyucu:
        okuyucu = self.baslat(uydu)
        self.bekle(lambda: self.alici.durumlar)
        okuyucu.saldir(yon)
        self.bekle(lambda: self.alici.kararlar)
        return okuyucu

    def test_degistirilmis_komutu_kart_reddeder(self):
        self.dene(HizliUydu(), Yon.KARTA)
        self.assertEqual(self.alici.kararlar, [(Yon.KARTA, Karar.REDDEDILDI)])
        self.assertEqual(self.alici.durumlar[-1].reddedilen_paket, 1)
        self.assertTrue(self.alici.durumlar[-1].guneste)

    def test_degistirilmis_telemetriyi_yer_istasyonu_reddeder(self):
        self.dene(HizliUydu(), Yon.YERE)
        self.assertEqual(self.alici.kararlar, [(Yon.YERE, Karar.REDDEDILDI)])
        self.bekle(lambda: self.alici.ozetler[-1].reddedilen == 1)
        # Gerçek paketler etkilenmedi.
        self.assertEqual((self.alici.ozetler[-1].kayip, self.alici.ozetler[-1].bozuk), (0, 0))

    def test_etiketi_denetlemeyen_kart_yakalanir(self):
        self.dene(HizliUydu(zaaf="etiket"), Yon.KARTA)
        self.assertEqual(self.alici.kararlar, [(Yon.KARTA, Karar.KABUL)])

    def test_senaryo_surerken_de_denenir(self):
        def istekler(okuyucu):
            okuyucu.senaryoyu_baslat(1, 7)
            okuyucu.saldir(Yon.KARTA)
            okuyucu.saldir(Yon.YERE)

        self.baslat(HizliUydu(), once=istekler)
        self.bekle(lambda: self.alici.senaryo_sonu)
        self.assertEqual(self.alici.senaryo_sonu, ["Tamamlandı"])
        self.assertEqual(sorted(self.alici.kararlar), [(yon, Karar.REDDEDILDI) for yon in sorted(Yon)])

    def test_paket_gelmeden_deneme_yapilamaz(self):
        self.baslat(CanliHat(), once=lambda o: (o.saldir(Yon.YERE), o.saldir(Yon.KARTA)))
        self.bekle(lambda: len(self.alici.kararlar) == 2)
        self.assertEqual(self.alici.kararlar, [(Yon.YERE, Karar.PAKET_YOK), (Yon.KARTA, Karar.CEVAP_YOK)])


if __name__ == "__main__":
    unittest.main()
