"""D4 ve D8 deney betiklerinin sahte uyduyla testleri. Saat sanaldır, testler beklemeden biter."""

import tempfile
import unittest
from pathlib import Path

from araclar.analiz.g4_gorev_tmr import OYLAR_DOSYASI, GorevTmrGrafigi
from araclar.analiz.g8_yorunge import YorungeGrafigi
from araclar.hata_enjeksiyonu import gorev_tmr_deneyi as d4
from araclar.hata_enjeksiyonu import oylama_logu
from araclar.hata_enjeksiyonu.olcum_kaydi import DeneyKimligi, kaydet
from araclar.senaryo import yorunge_deneyi as d8
from araclar.senaryo.yorunge import YORUNGE_S
from araclar.yer_istasyonu.cekirdek import paket as p
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import YerIstasyonu
from sahte_uydu import ANAHTAR, SahteUydu


def d4_yurut(uydu: SahteUydu, tur: int = 1) -> tuple[list[d4.Deneme], d4.GorevTmrDeneyi]:
    deney = d4.GorevTmrDeneyi(YerIstasyonu(uydu, ANAHTAR, uydu.saat), seed=1)
    return list(deney.yurut(tur)), deney


def d8_yurut(yorunge: int = 1, **ayarlar) -> d8.Sonuc:
    uydu = SahteUydu(**ayarlar)
    return d8.YorungeDeneyi(YerIstasyonu(uydu, ANAHTAR, uydu.saat)).yurut(yorunge)


class OylamaLoguTesti(unittest.TestCase):
    """Satırlar, kart kodunun PC'de gerçek FreeRTOS ile çalışan senaryosunun çıktısıdır."""

    def test_turlar(self):
        tur = oylama_logu.turu_coz("[oylama] tur 15, oylar 0 0 0, karar NORMAL, zaman 7002 ms")
        self.assertEqual(tur, oylama_logu.Tur(15, "000", "NORMAL", False, True, 7002))
        tur = oylama_logu.turu_coz(
            "[oylama] tur 21, oylar 0 0 -, karar NORMAL, UYUSMAZLIK maskelendi, zaman 10102 ms"
        )
        self.assertEqual(tur, oylama_logu.Tur(21, "00-", "NORMAL", True, True, 10102))
        self.assertIsNone(oylama_logu.turu_coz("[led] tur 7"))

    def test_kurtarma(self):
        satir = "[denetim] Guc3 gorevi yeniden baslatildi, sessizlik 1600 ms, deneme 1, zaman 11102 ms"
        self.assertEqual(oylama_logu.kurtarmayi_coz(satir), oylama_logu.Kurtarma("Guc3", True, 11102))


class GorevTmrTesti(unittest.TestCase):
    def test_saglam_kartta_hepsi_maskelenir(self):
        denemeler, _ = d4_yurut(SahteUydu(), tur=3)
        self.assertEqual(len(denemeler), 3 * len(d4.HATALAR) * len(d4.KOPYALAR))
        self.assertEqual([deneme for deneme in denemeler if not deneme.basarili], [])

    def test_sureler_kartin_saatiyle_olculur(self):
        denemeler, _ = d4_yurut(SahteUydu())
        sonuc = {(deneme.hata, deneme.kopya): deneme for deneme in denemeler}
        self.assertEqual((sonuc["girdi", 1].uyusmaz_tur, sonuc["girdi", 1].uyum_ms), (1, 500))
        self.assertIsNone(sonuc["girdi", 1].kurtarma_ms)
        self.assertEqual((sonuc["durum", 2].kurtarma_ms, sonuc["durum", 2].uyum_ms), (2100, 2500))
        self.assertEqual((sonuc["kilit", 3].kurtarma_ms, sonuc["kilit", 3].uyusmaz_tur), (1600, 3))

    def test_yeniden_baslatma_hakkinin_tazelenmesi_beklenir(self):
        uydu = SahteUydu()
        d4_yurut(uydu, tur=2)
        for kopya in d4.KOPYALAR:
            anlar = [an for an, k in uydu.enjeksiyonlar if k in (f"hata durum {kopya}", f"hata kopya {kopya}")]
            self.assertEqual(len(anlar), 4)
            for once, sonra in zip(anlar, anlar[1:]):
                self.assertGreater(sonra - once, d4.ZAMAN_ASIMI_MS * d4.IYILESME_KATI / 1000)

    def test_maskelenmeyen_hata_basarisiz_sayilir(self):
        denemeler, _ = d4_yurut(SahteUydu(maskeler=False))
        self.assertFalse(any(deneme.maskelendi or deneme.basarili for deneme in denemeler))

    def test_kurtarilmayan_kopya_basarisiz_sayilir(self):
        denemeler, _ = d4_yurut(SahteUydu(kurtarir=False))
        durum = next(deneme for deneme in denemeler if deneme.hata == "durum")
        self.assertEqual((durum.basarili, durum.aciklama), (False, "bozuk kopya yeniden başlatılmadı"))

    def test_sucsuz_gorevin_baslatilmasi_basarisiz_sayilir(self):
        denemeler, _ = d4_yurut(SahteUydu(suclu="Led"))
        durum = next(deneme for deneme in denemeler if deneme.hata == "durum")
        self.assertIn("Led", durum.aciklama)

    def test_logda_eksik_tur_gozden_kacmaz(self):
        _, deney = d4_yurut(SahteUydu())
        self.assertGreater(len(deney.oylar), 0)
        denemeler, _ = d4_yurut(SahteUydu(kayip_tur=range(4, 400, 5)))
        self.assertTrue(any("eksik tur" in deneme.aciklama for deneme in denemeler))


class YorungeTesti(unittest.TestCase):
    def test_modlar_sirayla_degisir(self):
        sonuc = d8_yurut(yorunge=3)
        self.assertEqual(sonuc.sorunlar, [])
        self.assertEqual(sonuc.gecisler, {no: list(d8.BEKLENEN_GECISLER) for no in (1, 2, 3)})
        self.assertAlmostEqual(sonuc.ornekler[-1].zaman_s, 3 * YORUNGE_S, delta=2)
        self.assertAlmostEqual(sum(not ornek.guneste for ornek in sonuc.ornekler), 90, delta=3)
        self.assertAlmostEqual(sum(ornek.saa for ornek in sonuc.ornekler), 36, delta=3)
        self.assertAlmostEqual(sum(ornek.pencere for ornek in sonuc.ornekler), 24, delta=3)

    def test_titreme_yakalanir(self):
        self.assertTrue(any("beklenen geçişler" in sorun for sorun in d8_yurut(histerezis=-150).sorunlar))

    def test_denenmeyen_esik_basarili_sayilmaz(self):
        sonuc = d8_yurut(akim_ua=3000)
        self.assertTrue(any("beklenen geçişler" in sorun for sorun in sonuc.sorunlar))

    def test_eksik_tur_yakalanir(self):
        self.assertTrue(any("tur eksik" in sorun for sorun in d8_yurut(kayip_tur=(60,)).sorunlar))

    def test_batarya_dolmazsa_senaryo_baslamaz(self):
        uydu = SahteUydu(akim_ua=12_000)
        uydu._enerji = 0
        with self.assertRaises(d8.SenaryoHatasi):
            d8.YorungeDeneyi(YerIstasyonu(uydu, ANAHTAR, uydu.saat)).yurut(1)

    def test_mod_ve_akim_denetimi(self):
        def durum(mod, doluluk, *akimlar, sonuc=p.Sonuc.BASARILI):
            kanallar = tuple(p.Kanal(3300, akim) for akim in akimlar)
            return p.Durum(1000, mod, True, True, doluluk, sonuc, 0, 0, 0, kanallar)

        normal = durum(p.GucModu.NORMAL, 900, 6000, 6000, 6000)
        self.assertEqual((d8.dolulugu_denetle(normal), d8.yukleri_denetle(normal, normal)), ("", ""))
        self.assertIn("NORMAL", d8.dolulugu_denetle(durum(p.GucModu.NORMAL, 300, 6000, 6000, 6000)))
        guvenli = durum(p.GucModu.GUVENLI, 100, 6000, 0, 6000)
        self.assertIn("faydalı yük açık", d8.yukleri_denetle(guvenli, guvenli))
        self.assertEqual(d8.yukleri_denetle(normal, guvenli), "")
        olcumsuz = durum(p.GucModu.NORMAL, 900, 0, 0, 0, sonuc=p.Sonuc.DONANIM_HATASI)
        self.assertIn("ölçülemedi", d8.yukleri_denetle(normal, olcumsuz))


class GrafikTesti(unittest.TestCase):
    def test_kayitlardan_grafik_uretilir(self):
        denemeler, deney = d4_yurut(SahteUydu(), tur=2)
        kimlik = DeneyKimligi("D4", "deneme", 1, {"tur": 2})
        with tempfile.TemporaryDirectory() as gecici:
            klasor = Path(gecici)
            kaydet(klasor / GorevTmrGrafigi.kaynak, kimlik, "abc1234", denemeler)
            kaydet(klasor / OYLAR_DOSYASI, kimlik, "abc1234", deney.oylar)
            kaydet(klasor / YorungeGrafigi.kaynak, kimlik, "abc1234", d8_yurut(yorunge=2).ornekler)
            for grafik in (GorevTmrGrafigi(), YorungeGrafigi()):
                self.assertTrue(grafik.uret(klasor, klasor).exists())


if __name__ == "__main__":
    unittest.main()
