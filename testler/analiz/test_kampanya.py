"""D9 kampanyasının sahte uyduyla testleri. Sahte kart sayıları bilinen hatalar üretir."""

import tempfile
import unittest
from pathlib import Path

from araclar.analiz.g9_kampanya import KampanyaGrafigi
from araclar.analiz.olcum_dosyasi import OlcumDosyasi
from araclar.analiz.t3_kampanya import KampanyaTablosu, kullanilabilirlik
from araclar.senaryo.kampanya import SEFI_KOMUTLARI, ArtanSayac, Dizi, Kampanya, sefi_plani
from araclar.senaryo.oynatici import SenaryoHatasi
from araclar.senaryo.yorunge import YORUNGE_S
from araclar.yer_istasyonu.cekirdek.paket import PaketTuru
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import YerIstasyonu
from sahte_uydu import ANAHTAR, SahteUydu
from testler.entegrasyon.faz5_kampanya import degerlendir, kampanyayi_kaydet

SEED = 7


class KampanyaUydusu(SahteUydu):
    """Her ECC hatasını korumalıda düzeltilmiş, korumasızda sessiz sayar. Her TMR hatası maskelenir."""

    def __init__(self, derleme="1 1 1 1", **ayarlar):
        super().__init__(**ayarlar)
        self._derleme = derleme
        self._acilis_ms = 0
        self._sdc = self._duzeltilen = self._maske = 0
        self.toplam_hata = 0
        self.kilitler: list[str] = []

    def _uygula(self, komut):
        if komut.tur != PaketTuru.HATA_ENJEKTE_ET or komut.yuk[:4] != b"hata" or komut.yuk == b"hata hardfault":
            super()._uygula(komut)
            return
        self.kilitler.append(komut.yuk.decode())
        if self._derleme.startswith("0"):
            self._reset_bitisi = self._ms + 2000
        else:
            self._yaz(f"[denetim] Led gorevi yeniden baslatildi, sessizlik 1600 ms, deneme 1, zaman {self._ms} ms")

    def _reseti_bitir(self):
        if not super()._reseti_bitir():
            return False
        self._acilis_ms = self._ms
        self._sdc = self._duzeltilen = self._maske = 0
        return True

    def _yaz(self, metin):
        super()._yaz(metin)
        if metin.startswith(("[seu]", "[mbu]")):
            self.toplam_hata += 1
            if " tmr " in metin:
                self._maske += 1
            elif self._derleme.startswith("0"):
                self._sdc += 1
            else:
                self._duzeltilen += 1
                self._yaz(f"[tarama] duzeltilen {self._duzeltilen}, kayip 0, zaman {self._kart_ms()} ms")

    def _kart_ms(self):
        return self._ms - self._acilis_ms

    def _ilerlet(self, sure_ms):
        super()._ilerlet(sure_ms)
        if self._reset_bitisi is None and self._kart_ms() % 1000 == 500:
            self._yaz(
                f"[hakem] derleme {self._derleme}, ecc sdc {self._sdc}, tmr sdc 0 maske {self._maske} kayip 0,"
                f" zaman {self._kart_ms()} ms"
            )


def kos(uydu, yorunge=2) -> Kampanya:
    kampanya = Kampanya(YerIstasyonu(uydu, ANAHTAR, uydu.saat), SEED, yorunge)
    kampanya.yurut()
    return kampanya


class SayacTesti(unittest.TestCase):
    def test_reset_oncesi_sayilar_kaybolmaz(self):
        sayac = ArtanSayac((0, 0))
        for zaman, degerler in ((1000, (1, 5)), (2000, (3, 6)), (500, (0, 1)), (900, (2, 1))):
            sayac.guncelle(zaman, degerler)
        self.assertEqual(sayac.toplam, (5, 7))

    def test_kaybolan_log_satiri_hata_sayisini_bozmaz(self):
        dizi = Dizi()
        for no in (1, 2, 5, 1, 3):  # 3 ve 4'ün satırı kayıp, sonra dizi baştan başlamış.
            dizi.hata(no)
        self.assertEqual(dizi.biten + dizi.son, 8)


class SefiPlaniTesti(unittest.TestCase):
    def test_ayni_seed_ayni_plan(self):
        self.assertEqual(sefi_plani(SEED, 40), sefi_plani(SEED, 40))
        self.assertNotEqual(sefi_plani(SEED, 40), sefi_plani(SEED + 1, 40))

    def test_turler_esit_dagilir_ve_yorungeye_sigar(self):
        plan = sefi_plani(SEED, 48)
        self.assertEqual(sorted(sefi.komut for sefi in plan), sorted(SEFI_KOMUTLARI * 2))
        self.assertTrue(all(0 < sefi.saniye < YORUNGE_S for sefi in plan))


class KampanyaTesti(unittest.TestCase):
    def test_korumali_kosuda_sayilar_dogru(self):
        uydu = KampanyaUydusu()
        kampanya = kos(uydu)
        ozet = kampanya.ozet()
        self.assertEqual(kampanya.derleme.ad, "korumali")
        self.assertAlmostEqual(ozet.sure_s, 2 * YORUNGE_S, delta=1)
        self.assertAlmostEqual(ozet.enjeksiyon, uydu.toplam_hata, delta=1)
        self.assertGreater(ozet.enjeksiyon, 200)
        self.assertAlmostEqual(ozet.ecc_duzeltilen + ozet.tmr_maskelenen, ozet.enjeksiyon, delta=5)
        self.assertEqual((ozet.ecc_sdc, ozet.tmr_sdc, ozet.sefi, ozet.kayip_paket), (0, 0, 1, 0))
        self.assertGreater(ozet.alinan_paket, 180)

    def test_korumasiz_kosuda_sessiz_hatalar_resetler_arasinda_toplanir(self):
        uydu = KampanyaUydusu("0 0 0 1", reset_ms=70_000)
        kampanya = kos(uydu)
        ozet = kampanya.ozet()
        beklenen_reset = 1 + (len(uydu.kilitler) or 1)  # Kendiliğinden bir reset ve plandaki SEFI.
        self.assertEqual(ozet.reset, beklenen_reset)
        self.assertGreater(ozet.ecc_sdc, 0.8 * ozet.enjeksiyon * 24 / 38)
        self.assertGreater(ozet.kesinti_s, 1.0 * beklenen_reset)
        zamanlar = [ornek.zaman_s for ornek in kampanya.zaman_cizelgesi()]
        self.assertEqual(zamanlar, sorted(zamanlar))
        self.assertEqual(kampanya.zaman[-1].ecc_sdc, ozet.ecc_sdc)

    def test_karisik_derleme_bastan_reddedilir(self):
        with self.assertRaisesRegex(SenaryoHatasi, "bir kısmı"):
            kos(KampanyaUydusu("1 0 1 1"))

    def test_enjeksiyonsuz_program_reddedilir(self):
        with self.assertRaisesRegex(SenaryoHatasi, "hakem satırı"):
            kos(SahteUydu())


class DegerlendirmeTesti(unittest.TestCase):
    def setUp(self):
        gecici = tempfile.TemporaryDirectory()
        self.addCleanup(gecici.cleanup)
        self.klasor = Path(gecici.name)

    def _kaydet(self, derleme, yorunge=2, tamam=True):
        kampanyayi_kaydet(kos(KampanyaUydusu(derleme), yorunge), SEED, yorunge, tamam, "abc1234", self.klasor)

    def test_grafik_ve_tablo_iki_kosudan_uretilir(self):
        self._kaydet("0 0 0 1")
        self._kaydet("1 1 1 1")
        self.assertTrue(degerlendir(self.klasor))
        for grafik in (KampanyaGrafigi(), KampanyaTablosu()):
            self.assertTrue(grafik.uret(self.klasor, self.klasor).exists())
        ozet = OlcumDosyasi(self.klasor / KampanyaTablosu.kaynak).satirlar[0]
        self.assertGreater(kullanilabilirlik(ozet), 0.99)

    def test_yalniz_bir_kosu_varken_oteki_eksik_bildirilir(self):
        self._kaydet("1 1 1 1")
        self.assertEqual(KampanyaGrafigi().eksik_olcumler(self.klasor), ["d9_zaman_korumasiz.csv"])
        self.assertTrue(degerlendir(self.klasor))

    def test_farkli_sureli_veya_yarim_kosu_gecmez(self):
        self._kaydet("0 0 0 1")
        self._kaydet("1 1 1 1", yorunge=1)
        self.assertFalse(degerlendir(self.klasor))
        self._kaydet("1 1 1 1", tamam=False)
        self.assertFalse(degerlendir(self.klasor))


if __name__ == "__main__":
    unittest.main()
