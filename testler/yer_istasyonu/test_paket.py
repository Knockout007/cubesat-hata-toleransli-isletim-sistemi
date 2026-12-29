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
    PAKET = p.SifreliPaket(p.PaketTuru.DURUM, 1, 7, bytes.fromhex("001000ff007f01"), bytes(range(16)))

    def test_her_tek_bit_hatasi_reddedilir(self):
        cerceve = p.cerceve_yap(self.PAKET)
        self.assertEqual(p.cerceve_coz(cerceve[1:-1]), self.PAKET)
        for bit in range(8, (len(cerceve) - 1) * 8):
            bozuk = bytearray(cerceve)
            bozuk[bit // 8] ^= 1 << (bit % 8)
            self.assertIsNone(p.cerceve_coz(bytes(bozuk[1:-1])), bit)

    def test_baska_surum_ve_kisa_paket_reddedilir(self):
        duz = cobs.coz(p.cerceve_yap(p.SifreliPaket(1, 1, 7, b"", bytes(16)))[1:-1])[:-2]
        for denenen, gecerli in ((duz, True), (b"\x01" + duz[1:], False), (duz[:-1], False)):
            kodlu = cobs.kodla(denenen + binascii.crc_hqx(denenen, 0xFFFF).to_bytes(2, "little"))
            self.assertEqual(p.cerceve_coz(kodlu) is not None, gecerli)


class TelemetriTesti(unittest.TestCase):
    def test_durum(self):
        yuk = bytes.fromhex(
            "04030201" "01" "03" "e803" "00" "05000000" "00010000" "0d0c0b0a"
            "e40c0000" "70170000" "e50c0000" "00000000" "e60c0000" "ffffffff"
        )
        durum = p.telemetriyi_coz(p.Paket(p.PaketTuru.DURUM, 0, yuk))
        self.assertEqual(durum.zaman_ms, 0x01020304)
        self.assertEqual(durum.mod, p.GucModu.DUSUK_GUC)
        self.assertTrue(durum.guneste and durum.faydali_yuk_acik)
        self.assertEqual((durum.doluluk_binde, durum.olcum_sonucu), (1000, p.Sonuc.BASARILI))
        self.assertEqual((durum.atilan_kayit, durum.bozuk_cerceve, durum.reddedilen_paket), (5, 256, 0x0A0B0C0D))
        self.assertEqual(durum.kanallar, (p.Kanal(3300, 6000), p.Kanal(3301, 0), p.Kanal(3302, -1)))

    def test_faydali_yuk(self):
        yuk = bytes.fromhex("e8030000" "00" "f1ffffff" "cd8b0100")
        olcum = p.telemetriyi_coz(p.Paket(p.PaketTuru.FAYDALI_YUK, 0, yuk))
        self.assertEqual(olcum, p.FaydaliYukOlcumu(1000, p.Sonuc.BASARILI, -1.5, 101_325))

    def test_cevap(self):
        cevap = p.telemetriyi_coz(p.Paket(p.PaketTuru.CEVAP, 0, bytes.fromhex("08070605040302018203")))
        self.assertEqual(cevap, p.Cevap(0x0102030405060708, p.PaketTuru.MOD_SINIRLA, p.Sonuc.GECERSIZ_PARAMETRE))

    def test_yigin(self):
        yigin = p.telemetriyi_coz(p.Paket(p.PaketTuru.YIGIN, 0, bytes.fromhex("e8030000" "6402" "0004") + b"Led"))
        self.assertEqual(yigin, p.YiginDurumu(1000, "Led", 612, 1024))

    def test_yuk_korumasi(self):
        yuk = bytes.fromhex("e8030000" "000000000000000000" "0102010000b0b30000" "0001000000feffffff")
        koruma = p.telemetriyi_coz(p.Paket(p.PaketTuru.YUK_KORUMASI, 0, yuk))
        yukler = (p.YukDurumu(False, 0, 0), p.YukDurumu(True, 258, 46_000), p.YukDurumu(False, 1, -2))
        self.assertEqual(koruma, p.YukKorumasi(1000, yukler))

    def test_anlasilmayan_icerik(self):
        for tur, yuk in ((0x01, b"kisa"), (0x03, bytes(8) + b"\x81\xff"), (0x04, bytes(7)), (0x04, bytes(8) + b"\xff"), (0x05, bytes(30)), (0x7F, b"")):
            with self.assertRaises(p.PaketHatasi):
                p.telemetriyi_coz(p.Paket(tur, 0, yuk))

    def test_enjektor_komutu_denetlenir(self):
        self.assertEqual(p.hata_enjekte_et("hata girdi 1").yuk, b"hata girdi 1")
        for metin in ("", "a" * 33, "hata dongu\nhata bloke", "hata döngü"):
            with self.assertRaises(ValueError):
                p.hata_enjekte_et(metin)


if __name__ == "__main__":
    unittest.main()
