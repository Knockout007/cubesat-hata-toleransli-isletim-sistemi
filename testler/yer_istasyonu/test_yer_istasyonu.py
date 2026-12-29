"""Akış ayırıcı, yer istasyonu, konsol ve deney kartının sahte seri portla testleri."""

import queue
import unittest
from dataclasses import replace
from unittest import mock

from araclar.hata_enjeksiyonu.kart import SeriKart
from araclar.yer_istasyonu import konsol
from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.ayirici import AkisAyirici
from araclar.yer_istasyonu.cekirdek.muhur import UYDU_KIMLIGI, YER_KIMLIGI, Muhur
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import (
    Anlasilmayan,
    DonemBilinmiyor,
    LogSatiri,
    Reddedilen,
    YerIstasyonu,
)
from sahte_hat import ANAHTAR, DONEM, UYDU, SahteHat
from sahte_hat import cerceve as sifreli_cerceve

OLCUM = bytes.fromhex("e8030000" "00" "fa000000" "cd8b0100")
DURUM = bytes.fromhex("e8030000" "00" "03" "e803" "00") + bytes(12) + bytes.fromhex("e40c000070170000") * 3


def cerceve(numara: int, **secenek) -> bytes:
    return sifreli_cerceve(p.PaketTuru.FAYDALI_YUK, numara, OLCUM, **secenek)


def numaralar(olaylar) -> list:
    return [olay.sayac & 0xFFFFFFFF if isinstance(olay, p.SifreliPaket) else olay for olay in olaylar]


class AyiriciTesti(unittest.TestCase):
    def test_log_ve_paketler_ayrilir_parcalanma_onemsizdir(self):
        akis = b"[led] tur 1\r\n" + cerceve(1) + b"[led] tur 2" + cerceve(2) + b"\r\n" + cerceve(3)
        for boy in (1, 3, 7, len(akis)):
            ayirici = AkisAyirici()
            olaylar = [o for i in range(0, len(akis), boy) for o in ayirici.ekle(akis[i : i + boy])]
            self.assertEqual(numaralar(olaylar), ["[led] tur 1", 1, 2, "[led] tur 2", 3])
            self.assertEqual(ayirici.bozuk_cerceve, 0)

    def test_yayinin_ortasinda_baglaninca_log_da_kaybolmaz(self):
        ayirici = AkisAyirici()
        olaylar = ayirici.ekle(cerceve(1)[5:] + b"[led] tur 5\r\n" + cerceve(2) + cerceve(3))
        self.assertEqual(numaralar(olaylar), ["[led] tur 5", 2, 3])

    def test_bozuk_cerceve_sayilir_sonraki_okunur(self):
        bozuk = bytearray(cerceve(1))
        bozuk[4] ^= 0x10
        ayirici = AkisAyirici()
        self.assertEqual(numaralar(ayirici.ekle(bytes(bozuk) + cerceve(2))), [2])
        self.assertEqual(ayirici.bozuk_cerceve, 1)

    def test_gonderirken_resetlenen_kartin_acilis_satirlari_hemen_gelir(self):
        """D5 kart resetini "merhaba" satırıyla ölçer; satır sonraki pakete kadar bekletilmemeli."""
        ayirici = AkisAyirici()
        self.assertEqual(ayirici.ekle(cerceve(1)[:9]), [])
        self.assertEqual(ayirici.hat_sustu(), [])
        self.assertEqual(ayirici.ekle(b"\r\nmerhaba\r\n"), ["merhaba"])

    def test_hat_susmadan_resetlenen_kartin_satirlari_da_kurtarilir(self):
        ayirici = AkisAyirici()
        acilis = b"\r\nmerhaba, kup uydu yazilimi basliyor\r\n[acilis] neden guc acilisi, boot 1, hizli reset 1/3\r\n"
        olaylar = ayirici.ekle(cerceve(1)[:9] + acilis)
        self.assertIn("merhaba, kup uydu yazilimi basliyor", olaylar)
        self.assertEqual(numaralar(ayirici.ekle(cerceve(2))), [2])


class YerIstasyonuTesti(unittest.TestCase):
    def kur(self, *parcalar, **secenek):
        self.hat = SahteHat(parcalar, **secenek)
        return YerIstasyonu(self.hat, ANAHTAR, self.hat.saat)

    def icerikler(self, istasyon) -> list:
        return [olay.icerik for olay in istasyon.oku()]

    def test_paketler_ve_log_cozulur(self):
        istasyon = self.kur(b"merhaba\r\n" + cerceve(1))
        log, olcum = (olay.icerik for olay in istasyon.oku())
        self.assertEqual(log, LogSatiri("merhaba"))
        self.assertEqual(olcum, p.FaydaliYukOlcumu(1000, p.Sonuc.BASARILI, 25.0, 101_325))

    def test_kayip_paket_sayilir_kart_reseti_sayilmaz(self):
        istasyon = self.kur(cerceve(10) + cerceve(13) + cerceve(14))
        istasyon.oku()
        self.assertEqual(istasyon.kayip_paket, 2)
        istasyon = self.kur(cerceve(500) + cerceve(1, donem=DONEM + 1) + cerceve(2, donem=DONEM + 1))
        istasyon.oku()
        self.assertEqual(istasyon.kayip_paket, 0)

    def test_komut_cevabini_bulur_diger_olaylar_kaybolmaz(self):
        istasyon = self.kur(cerceve(1))
        istasyon.oku()
        cevap = istasyon.komut_ver(p.mod_sinirla(p.GucModu.GUVENLI))
        self.assertEqual((cevap.komut_turu, cevap.sonuc), (p.PaketTuru.MOD_SINIRLA, p.Sonuc.BASARILI))
        self.assertEqual([olay.icerik for olay in istasyon.oku()], [LogSatiri("[led] tur 1"), cevap])

    def test_kaybolan_guc_komutu_yeniden_gonderilir(self):
        self.assertIsNotNone(self.kur(cerceve(1), yutulan_komut=2).komut_ver(p.durum_iste()))
        self.assertEqual(len(self.hat.gelen), 3)
        self.assertIsNone(self.kur(cerceve(1), yutulan_komut=3).komut_ver(p.durum_iste()))

    def test_hata_enjeksiyonu_kendiliginden_tekrarlanmaz(self):
        self.assertIsNone(self.kur(cerceve(1), yutulan_komut=1).komut_ver(p.hata_enjekte_et("hata dongu")))
        self.assertEqual(len(self.hat.gelen), 1)

    def test_anlasilmayan_paket_istasyonu_durdurmaz(self):
        istasyon = self.kur(sifreli_cerceve(0x7F, 1) + cerceve(2))
        icerikler = [olay.icerik for olay in istasyon.oku()]
        self.assertIsInstance(icerikler[0], Anlasilmayan)
        self.assertIsInstance(icerikler[1], p.FaydaliYukOlcumu)

    def test_tekrarlanan_ve_yanlis_anahtarli_paket_gosterilmez(self):
        yabanci = Muhur(bytes(16), UYDU_KIMLIGI, YER_KIMLIGI)
        istasyon = self.kur(cerceve(1) + cerceve(1) + cerceve(2, muhur=yabanci) + cerceve(2))
        tekrar, sahte = self.icerikler(istasyon)[1:3]
        self.assertIsInstance(tekrar, Reddedilen)
        self.assertIn("tekrar", tekrar.neden)
        self.assertIsInstance(sahte, Reddedilen)
        self.assertIn("etiket", sahte.neden)
        self.assertEqual((istasyon.reddedilen_paket, istasyon.kayip_paket, istasyon.bozuk_cerceve), (2, 0, 0))

    def test_sahte_sayac_gercek_paketleri_disarida_birakmaz(self):
        sahte = replace(UYDU.muhurle(p.Paket(p.PaketTuru.DURUM, 1)), sayac=2**64 - 1)
        icerikler = self.icerikler(self.kur(cerceve(1) + p.cerceve_yap(sahte) + cerceve(2)))
        self.assertIsInstance(icerikler[1], Reddedilen)
        self.assertIsInstance(icerikler[2], p.FaydaliYukOlcumu)

    def test_telemetri_gelmeden_komut_gonderilmez(self):
        istasyon = self.kur()
        self.assertIsNone(istasyon.komut_ver(p.durum_iste()))
        with self.assertRaises(DonemBilinmiyor):
            istasyon.gonder(p.durum_iste())
        self.assertEqual(self.hat.ham, [])

    def test_ilk_komut_telemetriyi_bekler(self):
        istasyon = self.kur(b"", b"", cerceve(1))
        self.assertIsNotNone(istasyon.komut_ver(p.durum_iste()))
        self.assertIsInstance(self.icerikler(istasyon)[0], p.FaydaliYukOlcumu)

    def test_kart_resetlenince_komut_yeni_donemle_yinelenir(self):
        istasyon = self.kur(cerceve(1))
        istasyon.oku()
        self.hat.donem += 1
        self.hat.ekle(b"", cerceve(1, donem=self.hat.donem))
        self.assertIsNotNone(istasyon.komut_ver(p.durum_iste()))
        self.assertEqual((self.hat.reddedilen, len(self.hat.gelen)), (1, 1))

    def test_komut_sayaci_yeniden_acilan_programda_da_buyur(self):
        """Windows saati milisaniyelerce aynı kalabilir; aynı anda verilen komutların sayaçları yine de farklıdır."""
        sayaclar = []
        for an_ns in (10**18, 10**18 + 10**6):
            istasyon = self.kur(cerceve(1))
            istasyon.oku()
            with mock.patch("time.time_ns", return_value=an_ns):
                sayaclar += [istasyon.gonder(p.durum_iste()) for _ in range(100)]
        self.assertEqual(sayaclar, sorted(set(sayaclar)))


class KonsolTesti(unittest.TestCase):
    def calistir(self, *satirlar, parcalar=(), hepsi=False) -> list[str]:
        self.hat = SahteHat(parcalar)
        girdi = queue.Queue()
        for satir in (*satirlar, "cik"):
            girdi.put(satir + "\n")
        cikti = []
        konsol.calistir(YerIstasyonu(self.hat, ANAHTAR, self.hat.saat), girdi, cikti.append, hepsi)
        return cikti

    def test_telemetri_ekrana_basilir(self):
        durum = sifreli_cerceve(p.PaketTuru.DURUM, 1, DURUM)
        cikti = self.calistir(parcalar=[durum + cerceve(2) + b"[led] tur 3\r\n[denetim] Guc1\r\n" + cerceve(2)])
        self.assertEqual(
            cikti,
            [
                "     1,0 s DURUM   NORMAL     batarya %100,0  güneş  yük açık  6,0 / 6,0 / 6,0 mA",
                "     1,0 s ÖLÇÜM   25,0 °C, 1013,25 hPa",
                "           log     [denetim] Guc1",
                "           RED     tekrarlanan veya çok eski paket, sayaç 0x700000002",
                "Kaybolan paket: 0, bozuk çerçeve: 0, reddedilen: 1",
            ],
        )

    def test_her_komut_karta_ulasir(self):
        satirlar = [*konsol.KOMUTLAR, "hata girdi 1", "seu ecc 60 42", "mbu tmr 0"]
        self.calistir(*satirlar, parcalar=[cerceve(1)])
        beklenen = [(komut.tur, komut.yuk) for komut in map(konsol.komutu_coz, satirlar)]
        self.assertEqual([(paket.tur, paket.yuk) for paket in self.hat.gelen], beklenen)

    def test_yalnizca_azalan_yigin_uyari_olarak_basilir(self):
        bol = p.YiginDurumu(1000, "Led", 612, 1024)
        az = p.YiginDurumu(1000, "Led", 100, 1024)
        self.assertIsNone(konsol.olayi_yaz(mock.Mock(icerik=bol)))
        self.assertEqual(konsol.olayi_yaz(mock.Mock(icerik=az)), "     1,0 s YIĞIN   Led: 100 / 1024 bayt boş")
        self.assertIn("612 / 1024", konsol.olayi_yaz(mock.Mock(icerik=bol), hepsi=True))

    def test_yalnizca_olay_yasayan_yukler_basilir(self):
        yukler = (p.YukDurumu(False, 0, 0), p.YukDurumu(True, 2, 46_000), p.YukDurumu(False, 1, 45_600))
        self.assertEqual(
            konsol.olayi_yaz(mock.Mock(icerik=p.YukKorumasi(1000, yukler))),
            "     1,0 s AKIM    ısıtıcı kesildi (olay 2, 46,0 mA), faydalı yük yeniden açıldı (olay 1, 45,6 mA)",
        )

    def test_yanlis_komut_gonderilmez(self):
        cikti = self.calistir("mod turbo", "")
        self.assertIn("bilinmeyen komut", cikti[0])
        self.assertEqual(self.hat.gelen, [])


class SeriKartTesti(unittest.TestCase):
    def test_deney_telemetri_arasindan_log_satirlarini_gorur(self):
        hat = SahteHat([b"[led] tur 1" + cerceve(1), b"\r\n" + cerceve(2) + b"[led] tur 2\r\n"])
        with SeriKart(hat=hat) as kart:
            bitis = kart.an() + 1.0
            self.assertEqual([kart.satir_oku(bitis).metin for _ in range(2)], ["[led] tur 1", "[led] tur 2"])
            self.assertIsNone(kart.satir_oku(kart.an()))
            kart.gonder("hata dongu")
        self.assertEqual(hat.ham, [b"hata dongu\n"])
        self.assertTrue(hat.kapandi)


if __name__ == "__main__":
    unittest.main()
