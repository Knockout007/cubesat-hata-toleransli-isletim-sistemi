"""COBS, çerçeve ve paket yerleşimi testleri. Beklenen baytlar karttaki C++ testlerindekilerle aynıdır."""

import binascii
import unittest

from araclar.yer_istasyonu.cekirdek import cobs
from araclar.yer_istasyonu.cekirdek import paket as p


class CobsTesti(unittest.TestCase):
    def test_bilinen_ornekler(self):
        self.assertEqual(cobs.kodla(b""), b"\x01")
        self.assertEqual(cobs.kodla(b"\0\0"), b"\x01\x01\x01")
        self.assertEqual(cobs.kodla(bytes.fromhex("11220033")), bytes.fromhex("0311220233"))

    def test_her_uzunlukta_geri_cozulur(self):
        for uzunluk in range(cobs.EN_UZUN_VERI + 1):
            for aralik in (1, 2, 7, 1000):
                veri = bytes(0 if i % aralik == 0 else (i | 1) & 0xFF for i in range(uzunluk))
                kodlu = cobs.kodla(veri)
                self.assertNotIn(0, kodlu)
                self.assertEqual(cobs.coz(kodlu), veri)

    def test_gecersiz_kod_reddedilir(self):
        for kodlu in ("", "00", "030022", "051122", "0311220533"):
            self.assertIsNone(cobs.coz(bytes.fromhex(kodlu)), kodlu)
        with self.assertRaises(ValueError):
            cobs.kodla(bytes(cobs.EN_UZUN_VERI + 1))


class CerceveTesti(unittest.TestCase):
    def test_kartla_ayni_baytlar(self):
        mod = p.mod_sinirla(p.GucModu.GUVENLI)
        self.assertEqual(p.cerceve_yap(p.Paket(mod.tur, 0x1234, mod.yuk)).hex(), "000801823412023bd700")
        self.assertEqual(p.cerceve_yap(p.Paket(p.durum_iste().tur, 0)).hex(), "0003018101031efe00")

    def test_her_tek_bit_hatasi_reddedilir(self):
        cerceve = p.cerceve_yap(p.Paket(p.PaketTuru.DURUM, 7, bytes.fromhex("001000ff007f01")))
        self.assertIsNotNone(p.cerceve_coz(cerceve[1:-1]))
        for bit in range(8, (len(cerceve) - 1) * 8):
            bozuk = bytearray(cerceve)
            bozuk[bit // 8] ^= 1 << (bit % 8)
            self.assertIsNone(p.cerceve_coz(bytes(bozuk[1:-1])), bit)

    def test_baska_surum_reddedilir(self):
        duz = b"\x02\x01\x00\x00"
        kodlu = cobs.kodla(duz + binascii.crc_hqx(duz, 0xFFFF).to_bytes(2, "little"))
        self.assertIsNone(p.cerceve_coz(kodlu))


class TelemetriTesti(unittest.TestCase):
    def test_durum(self):
        yuk = bytes.fromhex(
            "04030201" "01" "03" "e803" "00" "05000000" "00010000"
            "e40c0000" "70170000" "e50c0000" "00000000" "e60c0000" "ffffffff"
        )
        durum = p.telemetriyi_coz(p.Paket(p.PaketTuru.DURUM, 0, yuk))
        self.assertEqual(durum.zaman_ms, 0x01020304)
        self.assertEqual(durum.mod, p.GucModu.DUSUK_GUC)
        self.assertTrue(durum.guneste and durum.faydali_yuk_acik)
        self.assertEqual((durum.doluluk_binde, durum.olcum_sonucu), (1000, p.Sonuc.BASARILI))
        self.assertEqual((durum.atilan_kayit, durum.bozuk_cerceve), (5, 256))
        self.assertEqual(durum.kanallar, (p.Kanal(3300, 6000), p.Kanal(3301, 0), p.Kanal(3302, -1)))

    def test_faydali_yuk(self):
        yuk = bytes.fromhex("e8030000" "00" "f1ffffff" "cd8b0100")
        olcum = p.telemetriyi_coz(p.Paket(p.PaketTuru.FAYDALI_YUK, 0, yuk))
        self.assertEqual(olcum, p.FaydaliYukOlcumu(1000, p.Sonuc.BASARILI, -1.5, 101_325))

    def test_cevap(self):
        cevap = p.telemetriyi_coz(p.Paket(p.PaketTuru.CEVAP, 0, bytes.fromhex("34128203")))
        self.assertEqual(cevap, p.Cevap(0x1234, p.PaketTuru.MOD_SINIRLA, p.Sonuc.GECERSIZ_PARAMETRE))

    def test_anlasilmayan_icerik(self):
        for tur, yuk in ((0x01, b"kisa"), (0x03, b"\0\0\x81\xff"), (0x7F, b"")):
            with self.assertRaises(p.PaketHatasi):
                p.telemetriyi_coz(p.Paket(tur, 0, yuk))

    def test_enjektor_komutu_denetlenir(self):
        self.assertEqual(p.hata_enjekte_et("hata girdi 1").yuk, b"hata girdi 1")
        for metin in ("", "a" * 33, "hata dongu\nhata bloke", "hata döngü"):
            with self.assertRaises(ValueError):
                p.hata_enjekte_et(metin)


if __name__ == "__main__":
    unittest.main()
