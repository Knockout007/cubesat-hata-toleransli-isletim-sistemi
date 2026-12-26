"""D5 deney betiğinin sahte kartla testleri. Sahte kartın saati sanaldır, testler beklemeden biter."""

import tempfile
import unittest
from pathlib import Path

from araclar.analiz.g5_watchdog import WatchdogGrafigi
from araclar.analiz.istatistik import wilson_araligi
from araclar.analiz.olcum_dosyasi import OlcumDosyasi
from araclar.hata_enjeksiyonu import watchdog_deneyi as d5
from araclar.hata_enjeksiyonu.kart import Kart, Satir
from araclar.hata_enjeksiyonu.olcum_kaydi import DeneyKimligi, kaydet
from araclar.hata_enjeksiyonu.watchdog_deneyi import WatchdogDeneyi


class SahteKart(Kart):
    """Kart programının log satırlarını aynı biçimde üretir. Bozuk davranış parametrelerle seçilir."""

    LED_PERIYODU_S = 0.5

    def __init__(self, algilama_ms=1600, iwdg_s=2.0, neden="donanim watchdog'u", mod="normal mod", olu=()):
        self._algilama_ms = algilama_ms
        self._iwdg_s = iwdg_s
        self._neden = neden
        self._mod = mod
        self._olu = olu  # Bu komutlardan sonra kart susar.
        self._an = 0.0
        self._acilis = 0.0
        self._boot = 1
        self._led_ani = 0.0  # Sonraki LED turu.
        self._kuyruk: list[Satir] = []
        self.komutlar: list[str] = []

    def an(self) -> float:
        return self._an

    def satir_oku(self, bitis: float) -> Satir | None:
        if self._led_ani <= min([bitis] + [satir.an for satir in self._kuyruk]):
            self._an = max(self._an, self._led_ani)
            self._led_ani += self.LED_PERIYODU_S
            return Satir(self._an, "[led] tur 7")
        if self._kuyruk and self._kuyruk[0].an <= bitis:
            satir = self._kuyruk.pop(0)
            self._an = satir.an
            return satir
        self._an = bitis
        return None

    def gonder(self, komut: str) -> None:
        self.komutlar.append(komut)
        if komut == "sayac sifirla":
            self._ekle(0.0, "[enjektor] hizli reset sayaci sifirlandi, zaman {ms} ms")
        elif komut in ("hata dongu", "hata bloke"):
            self._gorevi_kilitle(komut)
        else:
            self._karti_resetle(komut)

    def _gorevi_kilitle(self, komut: str) -> None:
        self._ekle(0.0, f"[enjektor] {komut.split()[1]} basladi, zaman {{ms}} ms")
        if komut in self._olu:
            self._led_ani = float("inf")
            return
        sure = self._algilama_ms / 1000
        self._ekle(
            sure,
            f"[denetim] Led gorevi yeniden baslatildi, sessizlik {self._algilama_ms} ms, deneme 1, zaman {{ms}} ms",
        )
        self._ekle(sure, "[led] basladi, zaman {ms} ms")
        self._led_ani = self._an + sure

    def _karti_resetle(self, komut: str) -> None:
        olay = "hardfault basladi" if komut == "hata hardfault" else "denetleyici durdu"
        self._ekle(0.0, f"[enjektor] {olay}, zaman {{ms}} ms")
        self._boot += 1
        sure = self._iwdg_s + d5.LOG_PAYI_MS / 1000
        self._acilis = self._an + sure
        self._ekle(sure, "merhaba, kup uydu yazilimi basliyor")
        self._ekle(sure, f"[acilis] neden {self._neden}, boot {self._boot}, hizli reset 1/3, {self._mod}")
        self._ekle(sure, "[led] basladi, zaman {ms} ms")
        self._led_ani = self._acilis

    def _ekle(self, sonra_s: float, metin: str) -> None:
        an = self._an + sonra_s
        baslangic = self._acilis if self._acilis <= an else 0.0
        self._kuyruk.append(Satir(an, metin.replace("{ms}", str(round((an - baslangic) * 1000)))))


def dene(kart: SahteKart, tur: int = 1) -> dict[str, d5.Deneme]:
    return {deneme.hata: deneme for deneme in WatchdogDeneyi(kart, seed=1).yurut(tur)}


class WatchdogDeneyiTesti(unittest.TestCase):
    def test_saglam_kartta_tum_denemeler_gecer(self):
        denemeler = list(WatchdogDeneyi(SahteKart(), seed=1).yurut(30))
        self.assertEqual(len(denemeler), 30 * len(d5.HATALAR))
        self.assertEqual([deneme for deneme in denemeler if not deneme.basarili], [])

    def test_sureler_dogru_olculur(self):
        sonuc = dene(SahteKart(algilama_ms=1580, iwdg_s=2.5))
        self.assertEqual(sonuc["dongu"].algilama_ms, 1580)
        self.assertEqual(sonuc["bloke"].hizmet_ms, 1580)
        self.assertAlmostEqual(sonuc["hardfault"].algilama_ms, 2500, delta=1)
        self.assertAlmostEqual(sonuc["denetleyici"].hizmet_ms, 2500, delta=1)

    def test_yavas_algilama_basarisiz_sayilir(self):
        self.assertFalse(dene(SahteKart(algilama_ms=d5.EN_UZUN_ALGILAMA_MS + 1))["dongu"].basarili)
        self.assertTrue(dene(SahteKart(algilama_ms=d5.EN_UZUN_ALGILAMA_MS))["dongu"].basarili)

    def test_kurtarilmayan_gorev_deneyi_durdurmaz(self):
        sonuc = dene(SahteKart(olu=("hata dongu",)))
        self.assertFalse(sonuc["dongu"].basarili)
        self.assertEqual(len(sonuc), len(d5.HATALAR))

    def test_yanlis_reset_nedeni_basarisiz_sayilir(self):
        self.assertFalse(dene(SahteKart(neden="yazilim"))["hardfault"].basarili)

    def test_guvenli_mod_basarisiz_sayilir(self):
        self.assertIn("güvenli mod", dene(SahteKart(mod="GUVENLI MOD"))["hardfault"].aciklama)

    def test_her_denemeden_once_reset_sayaci_sifirlanir(self):
        kart = SahteKart()
        dene(kart)
        self.assertEqual(kart.komutlar[::2], ["sayac sifirla"] * len(d5.HATALAR))


class KayitTesti(unittest.TestCase):
    def test_kayit_geri_okunur_ve_grafik_uretir(self):
        denemeler = list(WatchdogDeneyi(SahteKart(), seed=1).yurut(3))
        with tempfile.TemporaryDirectory() as gecici:
            klasor = Path(gecici)
            kimlik = DeneyKimligi("D5", "deneme", 1, {"deneme": 3})
            kaydet(klasor / WatchdogGrafigi.kaynak, kimlik, "abc1234", denemeler)

            olcum = OlcumDosyasi(klasor / WatchdogGrafigi.kaynak)
            self.assertTrue(olcum.tekrar_uretilebilir)
            self.assertEqual(olcum.yapilandirma, {"deneme": "3"})
            self.assertEqual(olcum.satirlar[0]["hizmet_ms"], "1600")
            self.assertEqual(olcum.satirlar[0]["basarili"], "1")
            self.assertTrue(WatchdogGrafigi().uret(klasor, klasor).exists())


class WilsonTesti(unittest.TestCase):
    def test_bilinen_degerler(self):
        alt, ust = wilson_araligi(5, 10)
        self.assertAlmostEqual(alt, 0.2366, places=4)
        self.assertAlmostEqual(ust, 0.7634, places=4)
        self.assertAlmostEqual(wilson_araligi(30, 30)[0], 0.8865, places=4)


if __name__ == "__main__":
    unittest.main()
