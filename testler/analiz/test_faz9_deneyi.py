"""D7 BER taramasının testleri: sınıflandırma, teoriyle karşılaştırma ve kayıt."""

import contextlib
import io
import tempfile
import unittest
from dataclasses import replace
from pathlib import Path
from unittest import mock

from araclar.analiz.olcum_dosyasi import OlcumDosyasi
from araclar.senaryo import kanal_deneyi
from araclar.senaryo.kanal_deneyi import BER_DEGERLERI, Gonderim, Sonuc, ozetle, tara, teorik_basari
from testler.entegrasyon import faz9_kanal

DURUM_BITI = 640  # 80 bayt: 14 başlık, 45 yük, 16 etiket, 2 CRC, 1 COBS, 2 sınır.


class TaramaTesti(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.gonderimler = list(tara(300, seed=1))

    def test_her_ber_icin_istenen_sayida_paket_gider(self):
        self.assertEqual([ozet.ber for ozet in ozetle(self.gonderimler)], list(BER_DEGERLERI))
        self.assertEqual({ozet.paket for ozet in ozetle(self.gonderimler)}, {300})
        self.assertEqual({gonderim.bit for gonderim in self.gonderimler}, {DURUM_BITI})

    def test_paket_ancak_hic_biti_bozulmadiysa_ulasir(self):
        """Sınır baytları da dahil: teorik eğrideki bit sayısı ancak böyle doğru olur."""
        self.assertEqual([gonderim for gonderim in self.gonderimler if not gonderim.beklenen], [])
        self.assertEqual({g.sonuc for g in self.gonderimler if not g.cevrilen_bit}, {Sonuc.ULASTI})

    def test_ayni_seed_ayni_sonucu_verir(self):
        self.assertEqual(list(tara(300, seed=1)), self.gonderimler)
        self.assertNotEqual(list(tara(300, seed=2)), self.gonderimler)

    def test_tek_bit_nerede_bozulursa_bozulsun_yalnizca_o_paket_kaybolur(self):
        class TekHata(kanal_deneyi.GurultuluHat):
            """Üç paketin ikincisinde, sırası gelen biti bozar."""

            yer = 0

            def __init__(self, hat, ber, seed):
                super().__init__(hat, 0, seed)
                self._siradaki_hata = DURUM_BITI + self.yer

        with mock.patch.object(kanal_deneyi, "GurultuluHat", TekHata):
            for TekHata.yer in range(DURUM_BITI):
                sonuclar = [gonderim.sonuc for gonderim in tara(3, seed=1, ber_degerleri=(0.1,))]
                self.assertEqual(sonuclar, [Sonuc.ULASTI, Sonuc.KAYIP, Sonuc.ULASTI], TekHata.yer)


class DegerlendirmeTesti(unittest.TestCase):
    def degerlendir(self, gonderimler) -> bool:
        with contextlib.redirect_stdout(io.StringIO()):
            return faz9_kanal.degerlendir(gonderimler)

    def test_teori(self):
        self.assertAlmostEqual(teorik_basari(1e-3, DURUM_BITI), 0.5271, places=3)
        self.assertEqual(teorik_basari(0, DURUM_BITI), 1)

    def test_teoriyle_uyusan_olcum_gecer(self):
        self.assertTrue(self.degerlendir(list(tara(300, seed=1))))

    def test_yanlis_veri_veya_kayip_saglam_paket_gecmez(self):
        gonderimler = list(tara(300, seed=1))
        saglam = next(i for i, gonderim in enumerate(gonderimler) if gonderim.cevrilen_bit == 0)
        for sonuc in (Sonuc.KAYIP, Sonuc.YANLIS):
            bozuk = list(gonderimler)
            bozuk[saglam] = replace(bozuk[saglam], sonuc=sonuc)
            self.assertFalse(self.degerlendir(bozuk), sonuc)

    def test_teoriden_uzak_oran_gecmez(self):
        """BER'i yanlış uygulayan bir kanal, paketler tutarlı görünse de yakalanmalı."""
        gonderimler = [Gonderim(1e-3, no, DURUM_BITI, 0, Sonuc.ULASTI) for no in range(1, 301)]
        self.assertFalse(self.degerlendir(gonderimler))

    def test_olcum_dosyasi_kimligiyle_yazilir(self):
        with tempfile.TemporaryDirectory() as gecici, mock.patch.object(faz9_kanal, "HAM_KLASOR", Path(gecici)):
            with mock.patch("sys.argv", ["faz9_kanal", "--paket", "50"]), contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(faz9_kanal.main(), 0)
            olcum = OlcumDosyasi(Path(gecici) / faz9_kanal.CIKTI_DOSYASI)
        self.assertEqual((olcum.meta["deney"], olcum.yapilandirma["paket"]), ("D7", "50"))
        self.assertEqual(len(olcum.satirlar), 50 * len(BER_DEGERLERI))
        self.assertEqual(olcum.satirlar[0]["ber"], "1e-06")


if __name__ == "__main__":
    unittest.main()
