"""Gürültülü kanal taklidinin testleri: hata oranı, tekrarlanabilirlik ve yer istasyonuyla birlikte çalışması."""

import math
import unittest

from araclar.yer_istasyonu.cekirdek.gurultulu_hat import GurultuluHat
from araclar.yer_istasyonu.cekirdek.paket import FaydaliYukOlcumu, PaketTuru
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import YerIstasyonu
from sahte_hat import ANAHTAR, SahteHat, cerceve

OLCUM = bytes.fromhex("e8030000" "00" "fa000000" "cd8b0100")


def gecir(veri: bytes, ber: float, seed: int = 1, boy: int = 4096) -> bytes:
    """Veriyi `boy` baytlık parçalarla gürültülü hattan okur."""
    parcalar = [veri[i : i + boy] for i in range(0, len(veri), boy)]
    hat = GurultuluHat(SahteHat(parcalar), ber, seed)
    return b"".join(hat.read(boy) for _ in parcalar)


def hatali_bitler(gelen: bytes) -> list[int]:
    """Sıfırlardan oluşan veri gönderildiğinde bozulan bitlerin numaraları."""
    return [i * 8 + bit for i, bayt in enumerate(gelen) if bayt for bit in range(8) if bayt >> bit & 1]


class GurultuluHatTesti(unittest.TestCase):
    def test_ayni_seed_ayni_hatayi_uretir(self):
        veri = bytes(10_000)
        self.assertEqual(gecir(veri, 1e-3, seed=5), gecir(veri, 1e-3, seed=5))
        self.assertNotEqual(gecir(veri, 1e-3, seed=5), gecir(veri, 1e-3, seed=6))

    def test_okuma_parcalari_hatalarin_yerini_degistirmez(self):
        """Seri porttan her okumada farklı sayıda bayt gelir; ölçüm buna bağlı olsaydı tekrarlanamazdı."""
        veri = bytes(range(256)) * 20
        for boy in (1, 3, 57):
            self.assertEqual(gecir(veri, 1e-2, boy=boy), gecir(veri, 1e-2))

    def test_olculen_oran_istenen_orandir(self):
        bit_sayisi = 8_000_000
        for ber in (1e-4, 1e-3, 1e-2, 0.5):
            hata = len(hatali_bitler(gecir(bytes(bit_sayisi // 8), ber)))
            sapma = math.sqrt(bit_sayisi * ber * (1 - ber))
            self.assertLess(abs(hata - bit_sayisi * ber), 4 * sapma, ber)

    def test_hatalar_baytin_her_bitine_esit_dagilir(self):
        bitler = hatali_bitler(gecir(bytes(1_000_000), 1e-2))
        beklenen = len(bitler) / 8
        for yer in range(8):
            sayi = sum(bit % 8 == yer for bit in bitler)
            self.assertLess(abs(sayi - beklenen), 4 * math.sqrt(beklenen), yer)

    def test_hatalar_birbirinden_bagimsizdir(self):
        """Teorik eğri bağımsızlığa dayanır: bir hatanın hemen ardından gelen bit de BER kadar bozulmalı."""
        ber = 0.1
        bitler = hatali_bitler(gecir(bytes(100_000), ber))
        ardisik = sum(b - a == 1 for a, b in zip(bitler, bitler[1:]))
        beklenen = len(bitler) * ber
        self.assertLess(abs(ardisik - beklenen), 4 * math.sqrt(beklenen))

    def test_sifir_ber_veriyi_degistirmez(self):
        veri = bytes(range(256)) * 10
        self.assertEqual(gecir(veri, 0), veri)

    def test_sayaclar_gecen_ve_cevrilen_bitleri_verir(self):
        hat = GurultuluHat(SahteHat([bytes(5000), b"", bytes(5000)]), 1e-2, seed=3)
        gelen = b"".join(hat.read(5000) for _ in range(3))
        self.assertEqual(hat.gecen_bit, 80_000)
        self.assertEqual(hat.cevrilen_bit, len(hatali_bitler(gelen)))

    def test_gecersiz_ber_kabul_edilmez(self):
        for ber in (-0.1, 0.51, math.nan):
            with self.assertRaises(ValueError):
                GurultuluHat(SahteHat(), ber, seed=1)

    def test_giden_komut_bozulmaz_hat_kapanir(self):
        sahte = SahteHat()
        hat = GurultuluHat(sahte, 0.5, seed=1)
        hat.write(b"komut" * 100)
        hat.close()
        self.assertEqual(sahte.ham, [b"komut" * 100])
        self.assertTrue(sahte.kapandi)


class GurultuluIstasyonTesti(unittest.TestCase):
    PAKET = 300

    def olcumler(self, ber: float) -> list:
        akis = [cerceve(PaketTuru.FAYDALI_YUK, i + 1, OLCUM) for i in range(self.PAKET)]
        istasyon = YerIstasyonu(GurultuluHat(SahteHat(akis), ber, seed=1), ANAHTAR)
        return [o.icerik for _ in akis for o in istasyon.oku() if isinstance(o.icerik, FaydaliYukOlcumu)]

    def test_gurultusuz_hatta_butun_paketler_ulasir(self):
        self.assertEqual(len(self.olcumler(0)), self.PAKET)

    def test_gurultu_paket_kaybettirir_ama_yanlis_veri_gecirmez(self):
        ulasan = self.olcumler(1e-3)
        self.assertTrue(0 < len(ulasan) < self.PAKET)
        self.assertEqual(set(ulasan), {FaydaliYukOlcumu(1000, 0, 25.0, 101_325)})


if __name__ == "__main__":
    unittest.main()
