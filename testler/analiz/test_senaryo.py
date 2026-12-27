"""Yörünge senaryosu oynatıcısının sahte uyduyla testleri. Saat sanaldır, testler beklemeden biter."""

import unittest

from araclar.senaryo.oynatici import EN_COK_GECIKME_MS, Akis, Konum, Radyasyon, SenaryoHatasi, SenaryoOynatici
from araclar.senaryo.yorunge import GOLGE, PENCERE, SAA, YORUNGE_S, araliklar
from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import LogSatiri, YerIstasyonu
from sahte_uydu import ANAHTAR, SahteUydu

RADYASYON = Radyasyon(7, (Akis("seu", "ecc", 60), Akis("mbu", "tmr", 6)), saa_kati=10)


class Kayitci:
    def __init__(self):
        self.hata_anlari: list[Konum] = []
        self.durumlar: list[tuple[Konum, p.Durum]] = []

    def __call__(self, konum, olay):
        if isinstance(olay.icerik, LogSatiri) and olay.icerik.metin.startswith("[seu]"):
            self.hata_anlari.append(konum)
        elif isinstance(olay.icerik, p.Durum):
            self.durumlar.append((konum, olay.icerik))


def oynat(uydu: SahteUydu, yorunge=1, radyasyon=RADYASYON, resete_dayan=False) -> tuple[SenaryoOynatici, Kayitci]:
    kayitci = Kayitci()
    oynatici = SenaryoOynatici(YerIstasyonu(uydu, ANAHTAR, uydu.saat), kayitci, radyasyon, resete_dayan)
    oynatici.oynat(yorunge)
    return oynatici, kayitci


def dizi_baslatanlar(oynatici: SenaryoOynatici, yorunge: int) -> list[str]:
    return [a.komut for a in oynatici.adimlar if a.yorunge == yorunge and a.kabul and len(a.komut.split()) == 4]


class CizelgeTesti(unittest.TestCase):
    def test_evreler_yorungeye_sigar_ve_cakismaz(self):
        self.assertLessEqual(GOLGE.son, SAA.bas)
        self.assertLessEqual(SAA.son, PENCERE.bas)
        self.assertLess(PENCERE.son, YORUNGE_S)

    def test_araliklar(self):
        self.assertEqual(araliklar([0, 1, 2, 3, 4], [True, True, False, False, True]), [(0, 2), (4, 4)])
        self.assertEqual(araliklar([0, 1], [False, False]), [])


class OynaticiTesti(unittest.TestCase):
    def test_komutlar_sirayla_ve_zamaninda_gider(self):
        oynatici, _ = oynat(SahteUydu(), yorunge=2)
        beklenen = [
            (0.0, "golge"),
            (0.0, "seu ecc 60 1007"),
            (0.0, "mbu tmr 6 1007"),
            (30.0, "gunes"),
            (48.0, "seu ecc 600"),
            (48.0, "mbu tmr 60"),
            (60.0, "seu ecc 60"),
            (60.0, "mbu tmr 6"),
            (70.0, "durum"),
            (90.0, "golge"),
            (90.0, "seu ecc 60 2007"),
        ]
        self.assertEqual([(a.planlanan_s, a.komut) for a in oynatici.adimlar][: len(beklenen)], beklenen)
        self.assertEqual([a.komut for a in oynatici.adimlar[-2:]], ["seu ecc 0", "mbu tmr 0"])
        self.assertTrue(all(a.kabul and 0 <= a.gecikme_ms <= EN_COK_GECIKME_MS for a in oynatici.adimlar))

    def test_saada_hatalar_siklasir(self):
        _, kayitci = oynat(SahteUydu())
        saada = sum(SAA.icinde(konum.saniye) for konum in kayitci.hata_anlari)
        self.assertAlmostEqual(saada, 120, delta=12)
        self.assertAlmostEqual(len(kayitci.hata_anlari) - saada, 78, delta=12)

    def test_gunes_ve_golge_karta_ulasir(self):
        _, kayitci = oynat(SahteUydu(), radyasyon=None)
        for konum, durum in kayitci.durumlar:
            if min(abs(konum.saniye - an) for an in (0, GOLGE.son, YORUNGE_S)) > 1:
                self.assertEqual(durum.guneste, not GOLGE.icinde(konum.saniye))

    def test_cevapsiz_kartla_baslamaz(self):
        class SusanUydu(SahteUydu):
            def write(self, veri):
                return len(veri)

        with self.assertRaises(SenaryoHatasi):
            oynat(SusanUydu(), resete_dayan=True)

    def test_reset_normalde_senaryoyu_durdurur(self):
        with self.assertRaises(SenaryoHatasi):
            oynat(SahteUydu(reset_ms=20_000))

    def test_resetten_sonra_durum_geri_verilir(self):
        for ad, reset_ms in (("gölgede", 10_000), ("SAA'da", 50_000), ("güneşe çıkarken", 29_500)):
            with self.subTest(ad):
                oynatici, kayitci = oynat(SahteUydu(reset_ms=reset_ms), yorunge=2, resete_dayan=True)
                self.assertEqual(dizi_baslatanlar(oynatici, 1)[-2].split()[-1], "1008")
                self.assertEqual(dizi_baslatanlar(oynatici, 2), ["seu ecc 60 2007", "mbu tmr 6 2007"])
                for konum, durum in kayitci.durumlar:
                    an = (konum.yorunge - 1) * YORUNGE_S + konum.saniye
                    if an > reset_ms / 1000 + 5 and min(abs(konum.saniye - s) for s in (0, 30, 90)) > 1:
                        self.assertEqual(durum.guneste, not GOLGE.icinde(konum.saniye), konum)

    def test_saa_icindeki_resetten_sonra_oran_yuksek_kalir(self):
        oynatici, _ = oynat(SahteUydu(reset_ms=50_000), resete_dayan=True)
        self.assertIn("seu ecc 600 1008", dizi_baslatanlar(oynatici, 1))

    # Reset sınıra denk gelse de yeni yörünge ilk dizisiyle başlar; iki derlemenin karşılaştırılması buna bağlıdır.
    def test_yorunge_sinirindaki_reset_sonraki_diziyi_degistirmez(self):
        for reset_ms in range(88_000, 90_001, 250):
            with self.subTest(reset_ms):
                oynatici, _ = oynat(SahteUydu(reset_ms=reset_ms), yorunge=2, resete_dayan=True)
                self.assertEqual(dizi_baslatanlar(oynatici, 2)[-2:], ["seu ecc 60 2007", "mbu tmr 6 2007"])

    def test_karttan_buyuk_oran_reddedilir(self):
        with self.assertRaises(ValueError):
            Radyasyon(1, (Akis("seu", "ecc", 121),), saa_kati=10)


if __name__ == "__main__":
    unittest.main()
