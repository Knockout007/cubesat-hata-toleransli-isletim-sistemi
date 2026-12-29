"""Telemetri geçmişinin ve ana pencerenin testleri. Saat elle ilerletilir, ekranda pencere açılmaz."""

import math
import unittest
from dataclasses import replace

from matplotlib.colors import to_hex
from matplotlib.text import Text
from PySide6.QtGui import QIcon
from PySide6.QtWidgets import QPushButton, QStyleOptionViewItem
from qt_ortami import UYGULAMA  # Pencereden önce kurulmalı.

from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import LogSatiri, Olay, Reddedilen
from araclar.yer_istasyonu.gorunum.durum_seridi import DurumKarti
from araclar.yer_istasyonu.gorunum.ek_koruma import EkKoruma
from araclar.yer_istasyonu.gorunum.gecmis import PENCERE_S, Seri, TelemetriGecmisi
from araclar.yer_istasyonu.gorunum.grafikler import GrafikKarti
from araclar.yer_istasyonu.gorunum.guvenlik_paneli import GuvenlikPaneli
from araclar.yer_istasyonu.gorunum.hata_sayaclari import HataSayaclari
from araclar.yer_istasyonu.gorunum.komut_paneli import KomutPaneli
from araclar.yer_istasyonu.gorunum.pencere import AnaPencere
from araclar.yer_istasyonu.gorunum.saldiri_denemesi import HatOzeti, Karar, Yon
from araclar.yer_istasyonu.gorunum.uygulama import IKON


def durum(mod=p.GucModu.NORMAL, sonuc=p.Sonuc.BASARILI) -> p.Durum:
    kanallar = (p.Kanal(3300, 6300), p.Kanal(3290, 5600), p.Kanal(3310, 0))
    return p.Durum(12_000, mod, True, False, 870, sonuc, 0, 0, 0, kanallar)


def olcum(sonuc=p.Sonuc.BASARILI) -> p.FaydaliYukOlcumu:
    return p.FaydaliYukOlcumu(12_000, sonuc, 24.5, 101_325)


def tarama(duzeltilen: int, zaman_ms: int, kayip: int = 0) -> str:
    return f"[tarama] duzeltilen {duzeltilen}, kayip {kayip}, zaman {zaman_ms} ms"


def hakem(maske: int, zaman_ms: int) -> str:
    return f"[hakem] derleme 1 1 1 1, ecc sdc 0, tmr sdc 0 maske {maske} kayip 0, zaman {zaman_ms} ms"


UYUSMAZLIK = "[oylama] tur 7, oylar 0 2 0, karar NORMAL, UYUSMAZLIK maskelendi, zaman 3500 ms"
UYUMLU = "[oylama] tur 8, oylar 0 0 0, karar NORMAL, zaman 4000 ms"
KURTARMA = "[denetim] Guc2 gorevi yeniden baslatildi, sessizlik 1600 ms, deneme 1, zaman 5000 ms"
KURTARILAMADI = "[denetim] Led gorevi baslatilamadi, sessizlik 1600 ms, deneme 3, zaman 6000 ms"
ACILIS = ("merhaba, kup uydu yazilimi basliyor", "[acilis] neden yazilim, boot 2, hizli reset 1/3, normal mod")


class SeriTesti(unittest.TestCase):
    def test_eski_noktalar_atilir(self):
        seri = Seri(1)
        for an in range(200):
            seri.ekle(float(an), (an,))
        self.assertEqual(seri.sutun(0)[0], 199 - PENCERE_S)
        self.assertEqual(seri.zamanlar(199.0)[-1], 0.0)

    def test_kesintide_cizgi_kopar(self):
        seri = Seri(1)
        for an in (0.0, 1.0, 9.0):
            seri.ekle(an, (5.0,))
        self.assertEqual([math.isnan(d) for d in seri.sutun(0)], [False, False, True, False])

    def test_eskiyen_deger_guncel_sayilmaz(self):
        seri = Seri(1)
        seri.ekle(0.0, (1.0,))
        self.assertEqual(seri.son(1.0), (1.0,))
        self.assertIsNone(seri.son(3.0))


class GecmisTesti(unittest.TestCase):
    def test_telemetri_birimlerine_cevrilir(self):
        gecmis = TelemetriGecmisi()
        for icerik in (durum(), olcum(), LogSatiri("[led] tur 1")):
            gecmis.ekle(0.0, icerik)
        self.assertEqual(gecmis.akim_ma.son(0.0), (6.3, 5.6, 0.0))
        self.assertEqual(gecmis.gerilim_v.son(0.0), (3.3, 3.29, 3.31))
        self.assertEqual(gecmis.batarya_yuzde.son(0.0), (87.0,))
        self.assertEqual(gecmis.sicaklik_c.son(0.0), (24.5,))

    def test_okunamayan_sensorun_eski_degeri_cizilmez(self):
        gecmis = TelemetriGecmisi()
        gecmis.ekle(0.0, durum(sonuc=p.Sonuc.DONANIM_HATASI))
        gecmis.ekle(0.0, olcum(sonuc=p.Sonuc.ZAMAN_ASIMI))
        self.assertIsNone(gecmis.akim_ma.son(0.0))
        self.assertIsNone(gecmis.gerilim_v.son(0.0))
        self.assertIsNone(gecmis.sicaklik_c.son(0.0))
        self.assertEqual(gecmis.batarya_yuzde.son(0.0), (87.0,))  # Kart bataryayı yine bildirir.


class HataSayaclariTesti(unittest.TestCase):
    def ozet(self, *satirlar):
        sayaclar = HataSayaclari()
        for satir in satirlar:
            sayaclar.isle(satir)
        return sayaclar.ozet()

    def test_her_koruma_kendi_sayacini_artirir(self):
        ozet = self.ozet(tarama(4, 1000, kayip=1), hakem(3, 1500), UYUSMAZLIK, UYUMLU, KURTARMA, KURTARILAMADI, *ACILIS)
        self.assertEqual((ozet.ecc_duzeltilen, ozet.ecc_kayip), (4, 1))
        self.assertEqual((ozet.gorev_uyusmazligi, ozet.degisken_uyusmazligi), (1, 3))
        self.assertEqual((ozet.kurtarma, ozet.kurtarilamayan, ozet.son_kurtarilan), (1, 1, "Guc2"))
        self.assertEqual((ozet.reset, ozet.reset_nedeni), (1, "yazilim"))

    def test_reset_kartin_saydiklarini_silmez(self):
        ozet = self.ozet(tarama(4, 9000), hakem(3, 9500), *ACILIS, tarama(1, 800), hakem(2, 900))
        self.assertEqual((ozet.ecc_duzeltilen, ozet.degisken_uyusmazligi), (5, 5))


def koruma(zaman_ms: int, kesik: bool, olay: int) -> p.YukKorumasi:
    """Yalnızca ısıtıcı olay yaşar."""
    sakin = p.YukDurumu(False, 0, 0)
    return p.YukKorumasi(zaman_ms, (sakin, p.YukDurumu(kesik, olay, 46_000), sakin))


TASMA = "[denetim] Led yiginini tasirdi"
YASAK_YAZMA = "[denetim] Led korunan bellege eristi, adres 0x08000000, komut 0x08001234"


class EkKorumaTesti(unittest.TestCase):
    def setUp(self):
        self.veri = EkKoruma()

    def al(self, *icerikler) -> None:
        for icerik in icerikler:
            self.veri.isle(icerik)

    def test_reset_olay_sayisini_silmez_ama_yuk_acilmis_sayilir(self):
        self.al(koruma(9000, True, 2), p.YiginDurumu(9500, "Led", 612, 1024), durum())
        self.assertTrue(self.veri.yukler[1].kesik)
        self.al(replace(durum(), zaman_ms=800))
        self.assertFalse(self.veri.yukler[1].kesik)
        self.assertEqual(self.veri.yiginlar, {})
        self.al(koruma(1800, True, 1))
        self.assertEqual((self.veri.yukler[1].olay_sayisi, self.veri.yukler[1].kesik), (3, True))

    def test_iki_paket_arasinda_kaybolan_olay_da_sayilir(self):
        self.al(koruma(1000, True, 1), koruma(9000, True, 3))
        self.assertEqual(self.veri.yukler[1].olay_sayisi, 3)


class PencereTesti(unittest.TestCase):
    def setUp(self):
        self.an = 100.0
        self.pencere = AnaPencere("deneme", lambda: self.an)
        self.addCleanup(UYGULAMA.processEvents)  # Sıradaki çizimler pencere silinmeden bitsin.
        self.addCleanup(self.pencere.zamanlayici.stop)

    def al(self, *icerikler) -> None:
        self.pencere.olaylari_al([Olay(self.an, icerik) for icerik in icerikler])
        self.pencere.yenile()

    def etiketler(self) -> list[list[str]]:
        return [[yazi.get_text() for yazi in kart.etiketler] for kart in self.pencere.grafikler.kartlar]

    def test_her_guc_modu_gosterilir(self):
        for mod, yazi in zip(p.GucModu, ("NORMAL", "DÜŞÜK GÜÇ", "GÜVENLİ MOD"), strict=True):
            self.al(durum(mod))
            self.assertEqual(self.pencere.serit.mod.deger.text(), yazi)

    def test_durum_kartlari_doldurulur(self):
        self.al(durum())
        serit = self.pencere.serit
        yazilar = [k.deger.text() for k in (serit.batarya, serit.yorunge, serit.faydali_yuk, serit.saat)]
        self.assertEqual(yazilar, ["%87,0", "Güneşte", "Kapalı", "0:00:12"])
        self.assertEqual(serit.batarya.cubuk.value(), 870)

    def test_son_degerler_grafiklerde_yazar(self):
        self.al(durum(), olcum())
        self.assertEqual(
            self.etiketler(),
            [
                ["Radyo 6,3", "Isıtıcı 5,6", "Faydalı yük 0,0"],
                ["Radyo 3,30", "Isıtıcı 3,29", "Faydalı yük 3,31"],
                ["Doluluk 87,0"],
                ["Sensör 24,5"],
            ],
        )

    def test_hata_kartlari_log_satirlariyla_artar(self):
        hatalar = self.pencere.hatalar
        kartlar = (hatalar.ecc, hatalar.tmr, hatalar.watchdog, hatalar.reset)
        self.assertEqual([kart.deger.text() for kart in kartlar], ["0"] * 4)
        self.al(*map(LogSatiri, (tarama(4, 1000), hakem(3, 1500), UYUSMAZLIK, KURTARMA, *ACILIS)))
        self.assertEqual([kart.deger.text() for kart in kartlar], ["4", "4", "1", "1"])
        self.assertEqual(
            [kart.ayrinti.text() for kart in kartlar],
            ["Düzeltilemeyen: 0", "Görev: 1, değişken: 3, kayıp: 0", "Son görev: Guc2", "Son neden: yazılım"],
        )

    def test_ek_koruma_karti(self):
        kart = self.pencere.hatalar.ek_koruma
        self.assertEqual([yazi.text() for yazi in kart.yukler], ["Radyo: olay yok", "Isıtıcı: olay yok", "Faydalı yük: olay yok"])
        self.al(
            *(p.YiginDurumu(1000, ad, kalan, 1024) for ad, kalan in (("Led", 612), ("Log", 480), ("Led", 600))),
            *map(LogSatiri, (TASMA, YASAK_YAZMA, YASAK_YAZMA, KURTARMA)),
            koruma(60_000, True, 1),
        )
        self.assertEqual([yazi.text() for yazi in kart.yiginlar[:3]], ["Log: 480 / 1024", "Led: 600 / 1024", ""])
        self.assertEqual((kart.tasma.text(), kart.yasak_yazma.text()), ("Yığın taşması: 1", "Yasak yazma: 2"))
        self.assertEqual(kart.yukler[1].text(), "Isıtıcı: kapatıldı (1. olay)")
        self.al(koruma(62_000, False, 1))
        self.assertEqual(kart.yukler[1].text(), "Isıtıcı: 0:01:02 anında yeniden açıldı (1. olay)")

    def test_yalnizca_artan_sayac_kisa_sure_vurgulanir(self):
        hatalar = self.pencere.hatalar
        self.al(LogSatiri(tarama(1, 1000)))
        self.assertEqual((hatalar.ecc.vurgulu, hatalar.tmr.vurgulu), (True, False))
        self.an += 4.0
        self.pencere.yenile()
        self.assertFalse(hatalar.ecc.vurgulu)

    def test_veri_kesilince_eski_degerler_guncel_gibi_gosterilmez(self):
        self.al(durum())
        self.an += 3.0
        self.pencere.yenile()
        serit = self.pencere.serit
        self.assertEqual(serit.mod.deger.text(), "VERİ YOK")
        for kart in (serit.batarya, serit.yorunge, serit.faydali_yuk, serit.saat):
            self.assertEqual(kart.deger.text(), "–")
        self.assertEqual(serit.batarya.cubuk.value(), 0)
        self.assertEqual(self.etiketler()[2], ["Doluluk –"])

    def test_grafikler_saniyede_bir_kendiliginden_yenilenir(self):
        self.assertTrue(self.pencere.zamanlayici.isActive())
        self.assertEqual(self.pencere.zamanlayici.interval(), 1000)
        self.pencere.olaylari_al([Olay(self.an, durum())])
        cizgi = self.pencere.grafikler.akim.eksen.get_lines()[0]
        self.assertEqual(len(cizgi.get_xdata()), 0)
        self.pencere.zamanlayici.timeout.emit()
        self.assertEqual(list(cizgi.get_ydata()), [6.3])

    def test_kart_ve_grafik_basliklari_iki_noktayla_biter(self):
        kartlar = [k.baslik.text() for k in self.pencere.findChildren(DurumKarti)]
        grafikler = [k.eksen.get_title(loc="left") for k in self.pencere.findChildren(GrafikKarti)]
        self.assertEqual((len(kartlar), len(grafikler)), (13, 9))
        self.assertTrue(all(baslik.endswith(":") for baslik in kartlar + grafikler))

    def test_ikon_dosyasi_cizilebilir(self):
        self.assertFalse(QIcon(str(IKON)).pixmap(32, 32).isNull())

    def test_menu_sayfayi_degistirir_ustteki_kartlar_kalir(self):
        self.pencere.show()
        self.addCleanup(self.pencere.close)
        dugmeler = {dugme.text(): dugme for dugme in self.pencere.menu.findChildren(QPushButton)}
        self.assertEqual(list(dugmeler), ["Telemetri", "Hata Toleransı", "Komutlar", "Güvenlik"])
        for ad, sayfa in (("Hata Toleransı", self.pencere.hatalar), ("Telemetri", self.pencere.grafikler)):
            dugmeler[ad].click()
            self.assertIs(self.pencere.sayfalar.currentWidget(), sayfa)
            self.assertTrue(self.pencere.serit.isVisible() and self.pencere.baglanti.isVisible())

    def test_sayac_grafigi_sayfa_kapaliyken_de_birikir(self):
        self.al(LogSatiri(tarama(4, 1000)))
        self.an += 1.0
        self.al(LogSatiri(tarama(9, 2000)))
        self.pencere.menu.secildi.emit(1)
        ecc = self.pencere.hatalar.grafikler[0].eksen.get_lines()[0]
        self.assertEqual(list(ecc.get_ydata()), [0, 4, 9])

    def test_kopan_baglanti_yazar(self):
        self.assertEqual(self.pencere.baglanti.yazi.text(), "Bağlı: deneme")
        self.pencere.baglanti_koptu("kablo çekildi")
        self.assertIn("Bağlantı koptu: kablo çekildi", self.pencere.baglanti.yazi.text())
        self.assertFalse(self.pencere.komutlar.isEnabled())
        self.assertFalse(self.pencere.guvenlik.deneme_karti.isEnabled())

    def test_grafiklerin_yazilari_siyah_arial_ve_yalnizca_basliklar_kalin(self):
        self.al(durum(), olcum())
        for kart in (*self.pencere.grafikler.kartlar, *self.pencere.hatalar.grafikler, self.pencere.guvenlik.grafik):
            kart.tuval.draw()
            for yazi in kart.tuval.figure.findobj(Text):
                if yazi.get_text():
                    kalin = yazi is kart.eksen._left_title
                    gorunum = (yazi.get_fontfamily(), to_hex(yazi.get_color()), yazi.get_fontweight() == "bold")
                    self.assertEqual(gorunum, (["Arial"], "#000000", kalin), yazi.get_text())

    def test_pencere_hatasiz_cizilir(self):
        self.pencere.show()
        self.addCleanup(self.pencere.close)
        self.al(durum(), olcum())
        self.pencere.grafikler.akim.tuval.draw()
        UYGULAMA.processEvents()


class KomutPaneliTesti(unittest.TestCase):
    def setUp(self):
        self.panel = KomutPaneli(Seri(2), Seri(2))
        self.istekler: list[tuple[str, p.Komut]] = []
        self.senaryolar: list[tuple[int, int]] = []
        self.panel.komut_istendi.connect(lambda ad, komut: self.istekler.append((ad, komut)))
        self.panel.senaryo_istendi.connect(lambda yorunge, seed: self.senaryolar.append((yorunge, seed)))

    def bas(self, yazi: str, sira: int = 0) -> None:
        [d for d in self.panel.findChildren(QPushButton) if d.text() == yazi][sira].click()

    def gonderilen(self) -> list[str]:
        return [komut.yuk.decode() for _, komut in self.istekler]

    def test_uydu_dugmeleri_dogru_komutu_ister(self):
        for yazi in ("Normal", "Düşük", "Güvenli", "Aç", "Kapat", "Güneş", "Gölge"):
            self.bas(yazi)
        beklenen = [p.mod_sinirla(mod) for mod in p.GucModu]
        beklenen += [p.faydali_yuku_ac(True), p.faydali_yuku_ac(False), p.gunese_al(True), p.gunese_al(False)]
        self.assertEqual([komut for _, komut in self.istekler], beklenen)

    def test_bellek_hatasi_secimlerden_kurulur(self):
        self.panel.bit_turu.setCurrentIndex(1)
        self.panel.bolge.setCurrentIndex(1)
        self.panel.oran.setValue(120)
        self.panel.bit_seed.setValue(42)
        self.panel._bit_hatasi_baslat()
        self.assertEqual(self.gonderilen(), ["mbu tmr 120 42"])

    def test_durdur_butun_bellek_hatalarini_kapatir(self):
        self.panel._bit_hatasi_durdur()
        self.assertEqual(self.gonderilen(), ["seu ecc 0", "seu tmr 0", "mbu ecc 0", "mbu tmr 0"])

    def test_gorev_hatalarinin_komutlari(self):
        self.panel.kopya.setCurrentText("2")
        for sira in range(self.panel.gorev_hatasi.count()):
            self.panel.gorev_hatasi.setCurrentIndex(sira)
            self.bas("Enjekte et")
        kopyali = ["hata girdi 2", "hata durum 2", "hata kopya 2"]
        led = ["hata dongu", "hata bloke", "hata tasma", "hata yaz kod", "hata yaz kritik"]
        akim = ["hata akim 1", "hata akim 2", "hata akim 3"]
        self.assertEqual(self.gonderilen(), [*kopyali, *led, *akim, "hata hardfault", "hata denetleyici"])
        self.assertFalse(self.panel.kopya.isEnabled())

    def test_listede_yalnizca_secili_satir_kalin_yazilir(self):
        kutu = self.panel.bit_turu
        kutu.setCurrentIndex(1)
        kalinlar = []
        for sira in range(kutu.count()):
            secenek = QStyleOptionViewItem()
            kutu.itemDelegate().initStyleOption(secenek, kutu.model().index(sira, 0))
            kalinlar.append(secenek.font.bold())
        self.assertEqual(kalinlar, [False, True])

    def test_senaryo_dugmeleri_duruma_gore_acilir(self):
        self.panel.yorunge.setValue(2)
        self.panel.senaryo_seed.setValue(9)
        self.panel.senaryo_baslat.click()
        self.assertEqual(self.senaryolar, [(2, 9)])
        self.assertEqual((self.panel.senaryo_baslat.isEnabled(), self.panel.senaryo_durdur.isEnabled()), (False, True))
        self.panel.senaryoyu_goster(1, 50.4)
        self.assertEqual(self.panel.senaryo_durumu.text(), "Yörünge 1/2, 50. saniye\nGüneş, SAA geçişi")
        self.panel.senaryo_bitti("Tamamlandı")
        self.assertEqual((self.panel.senaryo_baslat.isEnabled(), self.panel.senaryo_durdur.isEnabled()), (True, False))

    def test_komut_sonuclari_en_yenisi_ustte_yazilir(self):
        self.panel.sonucu_yaz("a", p.Sonuc.BASARILI)
        self.panel.sonucu_yaz("b", None)
        yazilar = [self.panel.kayitlar.liste.item(sira).text().split("  ")[1] for sira in range(2)]
        self.assertEqual(yazilar, ["b: cevap yok", "a: kabul edildi"])


class GuvenlikPaneliTesti(unittest.TestCase):
    RET = Reddedilen("etiket tutmuyor: paket değiştirilmiş veya anahtarlar farklı")

    def setUp(self):
        self.panel = GuvenlikPaneli()

    def test_ret_uc_saniye_gorunur_sonra_yeni_paket_yazar(self):
        kart = self.panel.son_paket
        self.panel.olayi_al(Olay(10.0, durum()))
        self.assertEqual((kart.deger.text(), kart.ayrinti.text()), ("Doğrulandı", "Tür: durum"))
        self.panel.olayi_al(Olay(10.5, self.RET))
        self.panel.olayi_al(Olay(11.0, olcum()))
        self.assertEqual((kart.deger.text(), kart.ayrinti.text()), ("Reddedildi", "Etiket tutmuyor"))
        self.panel.olayi_al(Olay(13.5, olcum()))
        self.assertEqual(kart.deger.text(), "Doğrulandı")

    def test_log_satiri_dogrulanmis_paket_sayilmaz(self):
        self.panel.olayi_al(Olay(1.0, LogSatiri("[led] tur 1")))
        self.assertEqual(self.panel.son_paket.deger.text(), "–")

    def test_sayilar_ve_nonce(self):
        self.panel.guncelle(0.0)
        self.assertEqual(self.panel.nonce.deger.text(), "–")
        self.panel.olayi_al(Olay(1.0, replace(durum(), reddedilen_paket=3)))
        self.panel.ozeti_al(HatOzeti((7 << 32) + 1234, 2, 1, 0))
        self.panel.guncelle(1.0)
        self.assertEqual((self.panel.yerde.deger.text(), self.panel.kartta.deger.text()), ("2", "3"))
        self.assertEqual(self.panel.nonce.deger.text(), "0x7000004d2")
        self.assertEqual(self.panel.nonce.ayrinti.text(), "Açılış: 7, paket: 1234")

    def test_dugmeler_yonu_bildirir_ve_sonuc_yazilir(self):
        yonler = []
        self.panel.deneme_istendi.connect(yonler.append)
        for dugme in self.panel.findChildren(QPushButton):
            dugme.click()
        self.assertEqual(yonler, [Yon.KARTA, Yon.YERE])
        self.panel.sonucu_yaz(Yon.KARTA, Karar.REDDEDILDI)
        self.assertIn("Karta giden komut: reddedildi", self.panel.kayitlar.liste.item(0).text())


if __name__ == "__main__":
    unittest.main()
