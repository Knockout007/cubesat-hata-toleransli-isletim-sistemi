"""D7 deney betiğinin sahte uyduyla testleri. Saat sanaldır, testler beklemeden biter."""

import tempfile
import unittest
from collections import Counter
from pathlib import Path

from araclar.analiz.olcum_dosyasi import OlcumDosyasi
from araclar.analiz.t2_saldirilar import KONTROL, SALDIRILAR, SaldiriTablosu, _dipnot, _hucre
from araclar.hata_enjeksiyonu.olcum_kaydi import DeneyKimligi, kaydet
from araclar.senaryo.saldiri_deneyi import DeneyHatasi, Saldiri, SaldiriDeneyi, Sonuc, Yon
from sahte_uydu import ANAHTAR, SahteUydu

DENEME = 5


def yurut(uydu: SahteUydu, tekrar: int = DENEME, anahtar: bytes = ANAHTAR):
    deney = SaldiriDeneyi(uydu, anahtar, seed=1, saat=uydu.saat)
    return list(deney.yurut(tekrar)), deney


def basarisizlar(denemeler) -> set:
    return {(deneme.yon, deneme.saldiri) for deneme in denemeler if not deneme.basarili}


class SaldiriDeneyiTesti(unittest.TestCase):
    def test_saglam_uydu_ve_yer_istasyonu_her_saldiriyi_reddeder(self):
        denemeler, deney = yurut(SahteUydu(), tekrar=30)
        self.assertEqual(basarisizlar(denemeler), set())
        sayilar = Counter((deneme.yon, deneme.saldiri) for deneme in denemeler)
        self.assertEqual(sayilar, {(yon, saldiri): 30 for yon in Yon for saldiri in Saldiri})
        ozet = deney.ozet()
        self.assertEqual((ozet.resetten_onceki_donem, ozet.resetten_sonraki_donem), (1, 2))
        self.assertEqual((ozet.kaybolan_paket, ozet.bozuk_cerceve), (0, 0))
        self.assertGreater(ozet.alinan_paket, 30 * len(Saldiri))

    def test_zayif_uydu_yakalanir(self):
        """Test her zaman geçiyor olsaydı bir şey kanıtlamazdı."""
        uyduya = Yon.UYDUYA
        for zaaf, kacirilan in (
            ("etiket", {Saldiri.YUK, Saldiri.ETIKET, Saldiri.BASLIK, Saldiri.YANLIS_ANAHTAR, Saldiri.YANSITMA}),
            ("tekrar", {Saldiri.TEKRAR}),
            ("donem", {Saldiri.RESETTEN_ONCE}),
        ):
            denemeler, _ = yurut(SahteUydu(zaaf=zaaf))
            self.assertEqual(basarisizlar(denemeler), {(uyduya, saldiri) for saldiri in kacirilan}, zaaf)

    def test_karta_ulasmayan_saldiri_reddedilmis_sayilmaz(self):
        class SagirUydu(SahteUydu):
            """Uyduyu gölgeye alan komutlar ve sahteler yolda kaybolur."""

            def _komutu_ac(self, sifreli):
                komut = super()._komutu_ac(sifreli)
                if komut is None:
                    self._reddedilen -= 1
                return komut

        denemeler, _ = yurut(SagirUydu())
        uyduya = [d for d in denemeler if d.yon == Yon.UYDUYA and d.saldiri != Saldiri.KONTROL]
        self.assertEqual({d.sonuc for d in uyduya}, {Sonuc.BELIRSIZ})

    def test_anahtarlar_farkliysa_deney_baslamaz(self):
        with self.assertRaisesRegex(DeneyHatasi, "cevap gelmedi"):
            yurut(SahteUydu(), anahtar=bytes(16))


class SaldiriTablosuTesti(unittest.TestCase):
    def test_tablo_kayittan_uretilir(self):
        denemeler, _ = yurut(SahteUydu(zaaf="tekrar"))
        with tempfile.TemporaryDirectory() as gecici:
            klasor = Path(gecici)
            kaydet(klasor / SaldiriTablosu.kaynak, DeneyKimligi("D7", "deneme", 1, {"deneme": 5}), "abc1234", denemeler)
            olcum = OlcumDosyasi(klasor / SaldiriTablosu.kaynak)
            self.assertEqual(_hucre(olcum, "uydu", "tekrar", "reddedildi", "reddedildi"), "0/5 reddedildi")
            self.assertEqual(_hucre(olcum, "yer", "tekrar", "reddedildi", "reddedildi"), "5/5 reddedildi")
            self.assertIn("65/70", _dipnot(olcum))
            self.assertTrue(SaldiriTablosu().uret(klasor, klasor).exists())

    def test_tablo_deneydeki_butun_turleri_gosterir(self):
        self.assertEqual([kod for kod, _ in (KONTROL, *SALDIRILAR)], list(Saldiri))


if __name__ == "__main__":
    unittest.main()
