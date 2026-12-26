"""araclar/analiz için birim testleri. Proje kökünden: python -m unittest discover -s testler/analiz"""

import math
import tempfile
import unittest
from pathlib import Path

from araclar.analiz.__main__ import GRAFIKLER, HAM_KLASOR
from araclar.analiz.g2_scrubbing import bilimsel
from araclar.analiz.grafik import binlik, yuzde
from araclar.analiz.istatistik import kumeli_wilson_araligi, teorik_kayip_orani
from araclar.analiz.olcum_dosyasi import OlcumDosyasi

ORNEK_CSV = """# deney: D9
# commit: {commit}
# seed: 7
# yapilandirma: kelime=64; ecc=acik
x,y
1,2
3,4
"""


class OlcumDosyasiTesti(unittest.TestCase):
    def _olcum(self, icerik: str) -> OlcumDosyasi:
        with tempfile.TemporaryDirectory() as klasor:
            yol = Path(klasor) / "ornek.csv"
            yol.write_text(icerik, encoding="utf-8")
            return OlcumDosyasi(yol)

    def test_meta_veri_ve_satirlar_ayrilir(self):
        olcum = self._olcum(ORNEK_CSV.format(commit="abc1234"))
        self.assertEqual(olcum.meta["seed"], "7")
        self.assertEqual(olcum.yapilandirma, {"kelime": "64", "ecc": "acik"})
        self.assertEqual(olcum.satirlar, [{"x": "1", "y": "2"}, {"x": "3", "y": "4"}])

    def test_commit_edilmemis_kodun_olcumu_isaretlenir(self):
        self.assertTrue(self._olcum(ORNEK_CSV.format(commit="abc1234")).tekrar_uretilebilir)
        self.assertFalse(self._olcum(ORNEK_CSV.format(commit="abc1234-dirty")).tekrar_uretilebilir)
        self.assertFalse(self._olcum(ORNEK_CSV.format(commit="bilinmiyor")).tekrar_uretilebilir)

    def test_bos_dosya_reddedilir(self):
        with self.assertRaises(ValueError):
            self._olcum("# deney: D9\nx,y\n")


class IstatistikTesti(unittest.TestCase):
    def test_bagimsiz_orneklerde_bilinen_wilson_araligini_verir(self):
        # 10 bağımsız denemede 5 başarının yayımlanmış aralığı: 0,2366 - 0,7634.
        alt, ust = kumeli_wilson_araligi(0.5, math.sqrt(0.5 * 0.5 / 10))
        self.assertAlmostEqual(alt, 0.2366, places=4)
        self.assertAlmostEqual(ust, 0.7634, places=4)

    def test_kucuk_oranda_aralik_sifirin_altina_inmez(self):
        alt, ust = kumeli_wilson_araligi(1e-4, 9e-5)
        self.assertGreater(alt, 0.0)
        self.assertGreater(ust, 1e-4)

    def test_teori_simulatordeki_bagimsiz_hesapla_aynidir(self):
        olcum = OlcumDosyasi(HAM_KLASOR / "d2_scrubbing.csv")
        kelime = int(olcum.yapilandirma["kelime"])
        for satir in olcum.satirlar:
            hata_orani, aralik = float(satir["hata_orani_bit_s"]), float(satir["tarama_araligi_s"])
            hesap = teorik_kayip_orani(hata_orani, aralik, kelime)
            self.assertTrue(math.isclose(hesap, float(satir["teorik_oran_s"]), rel_tol=1e-6), satir)


class BicimTesti(unittest.TestCase):
    def test_sayilar_turkce_yazilir(self):
        self.assertEqual(yuzde(0.0123), "%1,23")
        self.assertEqual(yuzde(1.0), "%100")
        self.assertEqual(yuzde(1e-6), "%0,0001")
        self.assertEqual(binlik(7410000), "7.410.000")
        self.assertEqual(bilimsel(3e-6), r"$3\times10^{-6}$")
        self.assertEqual(bilimsel(1e-5), r"$10^{-5}$")


class GrafikTesti(unittest.TestCase):
    def test_her_grafik_png_uretir(self):
        with tempfile.TemporaryDirectory() as klasor:
            # Kart deneylerinin grafikleri, ölçüm yapılana kadar atlanır; kendi testleri sahte veriyledir.
            for grafik in (g for g in GRAFIKLER if (HAM_KLASOR / g.kaynak).exists()):
                hedef = grafik.uret(HAM_KLASOR, Path(klasor))
                self.assertEqual(hedef.name, f"{grafik.kod}.png")
                self.assertEqual(hedef.read_bytes()[:8], b"\x89PNG\r\n\x1a\n")


if __name__ == "__main__":
    unittest.main()
