"""Şifreleme, anahtar dosyası ve tekrar penceresi testleri."""

import tempfile
import unittest
from dataclasses import replace
from pathlib import Path

from araclar.yer_istasyonu.cekirdek import anahtar
from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.muhur import Muhur, RedHatasi
from araclar.yer_istasyonu.cekirdek.tekrar_penceresi import PENCERE, TekrarPenceresi, donem
from sahte_hat import ANAHTAR, UYDU

YER = Muhur(ANAHTAR)


class MuhurTesti(unittest.TestCase):
    def test_kartla_ayni_baytlar(self):
        """Aynı değerler testler/birim/test_paket_muhru.cpp içindedir."""
        komut = p.Paket(p.PaketTuru.MOD_SINIRLA, 0x0102030405060708, bytes.fromhex("0700000002"))
        self.assertEqual(
            p.cerceve_yap(YER.muhurle(komut)).hex(),
            "000402820201012008070605040302014c017aaba5bbdf1a92ed879a51a8279705d9198f7636d000",
        )
        cevap = p.Paket(p.PaketTuru.CEVAP, 0x0000000700000001, bytes.fromhex("08070605040302018200"))
        self.assertEqual(
            p.cerceve_yap(UYDU.muhurle(cevap)).hex(),
            "0004020301010102010101020701011d4939537b93b0aaea3e6572a732a08d4a92f6f5946649feabb1a06c5300",
        )

    def test_her_yuk_boyunda_acilir(self):
        for boy in range(p.EN_UZUN_YUK + 1):
            paket = p.Paket(p.PaketTuru.DURUM, boy + 1, bytes(boy))
            self.assertEqual(YER.ac(UYDU.muhurle(paket)), paket)

    def test_degisen_paket_reddedilir(self):
        saglam = UYDU.muhurle(p.Paket(p.PaketTuru.DURUM, 5, b"\1\2\3\4"))
        degisenler = [replace(saglam, tur=saglam.tur ^ 1 << bit) for bit in range(8)]
        degisenler += [replace(saglam, cihaz=saglam.cihaz ^ 1 << bit) for bit in range(32)]
        degisenler += [replace(saglam, sayac=saglam.sayac ^ 1 << bit) for bit in range(64)]
        for alan in ("yuk", "etiket"):
            baytlar = getattr(saglam, alan)
            sayi = int.from_bytes(baytlar)
            degisenler += [
                replace(saglam, **{alan: (sayi ^ 1 << bit).to_bytes(len(baytlar))}) for bit in range(len(baytlar) * 8)
            ]
        self.assertEqual(len(degisenler), 264)
        for paket in degisenler:
            with self.assertRaises(RedHatasi):
                YER.ac(paket)

    def test_yanlis_anahtar_ve_yansitma_reddedilir(self):
        with self.assertRaisesRegex(RedHatasi, "etiket"):
            Muhur(bytes(16)).ac(UYDU.muhurle(p.Paket(p.PaketTuru.DURUM, 1)))
        with self.assertRaisesRegex(RedHatasi, "gönderen"):
            YER.ac(YER.muhurle(p.Paket(p.PaketTuru.DURUM_ISTE, 1)))


class AnahtarTesti(unittest.TestCase):
    def setUp(self):
        klasor = tempfile.TemporaryDirectory()
        self.addCleanup(klasor.cleanup)
        self.yol = Path(klasor.name) / "deneme.key"

    def test_uretilen_anahtar_okunur_ve_her_seferinde_baskadir(self):
        anahtar.uret(self.yol)
        ilk = anahtar.oku(self.yol)
        self.assertEqual(len(ilk), anahtar.ANAHTAR_BOYU)
        self.yol.unlink()
        anahtar.uret(self.yol)
        self.assertNotEqual(anahtar.oku(self.yol), ilk)

    def test_var_olan_anahtar_ezilmez(self):
        anahtar.uret(self.yol)
        ilk = anahtar.oku(self.yol)
        with self.assertRaises(FileExistsError):
            anahtar.uret(self.yol)
        self.assertEqual(anahtar.oku(self.yol), ilk)

    def test_eksik_veya_bozuk_dosya_anlatilir_anahtar_yazilmaz(self):
        with self.assertRaisesRegex(anahtar.AnahtarHatasi, "anahtar_uret"):
            anahtar.oku(self.yol)
        for metin in ("", "00" * 15, "AB" * 16, "zz" * 16, "00" * 16 + "\n" + "00" * 16):
            self.yol.write_text(metin)
            with self.assertRaises(anahtar.AnahtarHatasi) as hata:
                anahtar.oku(self.yol)
            if metin:
                self.assertNotIn(metin, str(hata.exception))


class TekrarPenceresiTesti(unittest.TestCase):
    def kur(self, *sayaclar) -> TekrarPenceresi:
        pencere = TekrarPenceresi()
        self.assertEqual([s for s in sayaclar if not pencere.kabul_et(s)], [])
        return pencere

    def test_her_paket_bir_kez_kabul_edilir(self):
        pencere = self.kur(*range(100, 300))
        self.assertFalse(any(pencere.kabul_et(s) for s in range(100, 300)))
        self.assertEqual(pencere.kayip, 0)

    def test_geciken_paket_pencere_icindeyse_kabul_edilir(self):
        pencere = self.kur(1, 100, 100 - PENCERE + 1)
        self.assertFalse(pencere.kabul_et(100 - PENCERE))
        self.assertEqual(pencere.kayip, 98 - 1)
        self.assertFalse(pencere.kabul_et(100 - PENCERE + 1))

    def test_reset_kayip_sayilmaz_eski_donem_reddedilir(self):
        yeni = 8 << 32
        pencere = self.kur((7 << 32) + 500, yeni + 1, yeni + 2)
        self.assertEqual(pencere.kayip, 0)
        self.assertFalse(pencere.kabul_et((7 << 32) + 501))
        self.assertTrue(pencere.kabul_et(yeni + 4))
        self.assertEqual(pencere.kayip, 1)

    def test_yeni_donemin_ilk_paketleri_kaybolursa_sayilir(self):
        self.assertEqual(self.kur((7 << 32) + 500, (8 << 32) + 4).kayip, 3)

    def test_donem_sayacin_ust_yarisidir(self):
        self.assertEqual(donem((7 << 32) + 500), 7)


if __name__ == "__main__":
    unittest.main()
