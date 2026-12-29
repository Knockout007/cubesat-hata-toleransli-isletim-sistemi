"""D6 araçlarının testleri: .map okuyucu, karttan gelen ölçüm raporu, G6a, G6b ve T1."""

import tempfile
import unittest
from pathlib import Path

from araclar.analiz.g6a_bellek import BellekGrafigi
from araclar.analiz.g6b_islemci import KORUMASIZ_DOSYASI, IslemciGrafigi, grup_yukleri
from araclar.analiz.olcum_dosyasi import OlcumDosyasi
from araclar.analiz.t1_cevrimler import CevrimTablosu, hesapla
from araclar.ek_yuk import harita
from araclar.ek_yuk.kart_olcumu import OlcumHatasi, akim_olc, olc
from araclar.hata_enjeksiyonu.olcum_kaydi import DeneyKimligi, kaydet
from araclar.yer_istasyonu.cekirdek.yer_istasyonu import YerIstasyonu
from sahte_uydu import ANAHTAR, SahteUydu

HARITA = """
.text           0x08000000       0x64 bu satır başlıktan önce, sayılmaz
Linker script and memory map

.text           0x080001d0      0x100
 *(.text*)
 .text._ZN7kupuydu13hata_tolerans13HammingSecded5kodlaEm
                0x080001d0       0x40 libkupuydu_cekirdek.a(hamming_secded.cpp.obj)
                0x080001d0                kupuydu::hata_tolerans::HammingSecded::kodla(unsigned long)
 .text.xTaskCreate
                0x08000210       0x80 freertos/libfreertos_kernel.a(tasks.c.obj)
 .text          0x08000290       0x30 C:/Bir Yer/lib/hard\\libgcc.a(_udivmoddi4.o)
 *fill*         0x080002c0       0x10
.rodata         0x080002d0       0x30
 .rodata.a.str1.1
                0x080002d0       0x30 kaynak/platform/stm32f4/CMakeFiles/kupuydu_ucus.dir/uygulama.cpp.obj
                                 0x20 (size before relaxing)
 .rodata.b.str1.1
                0x08000300       0x20 libkupuydu_rtos.a(denetleyici_task.cpp.obj)
.data           0x20000000        0x8 load address 0x08000300
 .data.uwTick   0x20000000        0x8 kaynak/x/STM32_Drivers.dir/stm32f4xx_hal.c.obj
.bss            0x20000008      0x500 load address 0x08000308
 .bss._ZN12_GLOBAL__N_112s_eccBolgesiE
                0x20000008      0x200 kaynak/platform/stm32f4/CMakeFiles/kupuydu_ucus.dir/uygulama.cpp.obj
 .bss._ZN12_GLOBAL__N_114s_gucYiginlariE
                0x20000208      0x1e0 kaynak/platform/stm32f4/CMakeFiles/kupuydu_ucus.dir/uygulama.cpp.obj
 .bss._ZN12_GLOBAL__N_112s_korunanGucE
                0x200003e8      0x100 kaynak/platform/stm32f4/CMakeFiles/kupuydu_ucus.dir/uygulama.cpp.obj
 .bss._ZN12_GLOBAL__N_115s_yiginIzleyiciE
                0x200004e8       0x20 kaynak/platform/stm32f4/CMakeFiles/kupuydu_ucus.dir/uygulama.cpp.obj
.debug_info     0x00000000    0x99999
"""

TASKLAR = {"Guc1": 300, "Log": 1200, "Olcum": 0, "IDLE": 28_500}


class OlcumUydusu(SahteUydu):
    """Ölçüm derlemesinin 30 saniyede bir yazdığı raporu üretir."""

    def __init__(self, korumali=True, tasklar=None, kayip="yok", **ayarlar):
        super().__init__(**ayarlar)
        self._korumali = int(korumali)
        self._tasklar = tasklar or TASKLAR
        self._kayip = kayip

    def _ilerlet(self, sure_ms):
        onceki = self._ms // 30_000
        super()._ilerlet(sure_ms)
        if self._ms // 30_000 > onceki:
            for satir in self._rapor():
                if self._kayip not in satir:
                    self._yaz(satir)
                else:
                    self._kayip = "yok"  # Satır yalnızca ilk raporda kaybolur.

    def _rapor(self):
        k = self._korumali
        yield f"[olcum] tmr {k}, ecc {k}, watchdog {k}, saat 180000000 Hz, bolge 1024 kelime"
        islemler = ("bos", "tmr_yaz", "tmr_oku", "ecc_kodla", "ecc_coz", "ecc_tara", "aes_sifrele", "aes_coz")
        for sira, islem in enumerate(islemler):
            cevrim = 2 + 180 * sira
            yield f"[cevrim] {islem} adet 1000, ortalama {cevrim}.0, std 0.5, en az {cevrim}, en cok {cevrim + 18}"
        yield f"[yuk] pencere 30000000 us, task {len(self._tasklar)}"
        for task, sure_ms in self._tasklar.items():
            yield f"[yuk] {task} {sure_ms * 1000} us"


def kart_olc(uydu, pencere=2):
    return olc(YerIstasyonu(uydu, ANAHTAR, uydu.saat), pencere)


class HaritaTesti(unittest.TestCase):
    def setUp(self):
        self.moduller = {modul.modul: modul for modul in harita.oku(HARITA, "korumali")}

    def test_toplamlar_bolum_boylarina_esit(self):
        self.assertEqual(sum(m.flash for m in self.moduller.values()), 0x100 + 0x30 + 0x8)
        self.assertEqual(sum(m.ram for m in self.moduller.values()), 0x8 + 0x500)

    def test_flash_kaynak_dosyaya_gore_ayrilir(self):
        self.assertEqual(self.moduller[harita.ECC].flash, 0x40)
        self.assertEqual(self.moduller[harita.RTOS].flash, 0x80)
        self.assertEqual(self.moduller[harita.KUTUPHANE].flash, 0x30 + 0x10)
        self.assertEqual(self.moduller[harita.DONANIM].flash, 0x8)

    def test_birlesen_metinler_iki_kez_sayilmaz(self):
        self.assertEqual(self.moduller[harita.UYGULAMA].flash, 0x18)
        self.assertEqual(self.moduller[harita.WATCHDOG].flash, 0x18)

    def test_yedek_kopyalar_ek_yuk_sayilir(self):
        self.assertEqual(self.moduller[harita.ECC].ram, 0x100)
        self.assertEqual(self.moduller[harita.TMR].ram, 0x40)
        self.assertEqual(self.moduller[harita.UYGULAMA].ram, 0x100 + 0x20 + (0x100 - 148))

    def test_ek_koruma_nesnelerin_icinden_ayrilir(self):
        self.assertEqual(self.moduller[harita.EK_KORUMA].ram, 3 * 128 + 148 + 0x20)

    def test_korumasindan_kucuk_nesne_reddedilir(self):
        with self.assertRaisesRegex(harita.HaritaHatasi, "s_gucYiginlari"):
            harita.oku(HARITA.replace("0x1e0", "0x60"), "korumali")

    def test_map_olmayan_dosya_reddedilir(self):
        with self.assertRaises(harita.HaritaHatasi):
            harita.oku("Linker script and memory map\n", "korumali")


class KartOlcumuTesti(unittest.TestCase):
    def test_rapor_okunur(self):
        olcum = kart_olc(OlcumUydusu())
        self.assertEqual(olcum.derleme.ad, "korumali")
        self.assertEqual(len(olcum.cevrimler), 8)
        self.assertEqual({yuk.pencere for yuk in olcum.yukler}, {1, 2})
        self.assertEqual(sum(yuk.sure_us for yuk in olcum.yukler), 2 * 30_000_000)

    def test_satiri_kaybolan_rapor_kullanilmaz(self):
        self.assertEqual(len(kart_olc(OlcumUydusu(kayip="] Log"), pencere=1).yukler), len(TASKLAR))

    def test_islemi_eksik_rapor_reddedilir(self):
        with self.assertRaisesRegex(OlcumHatasi, "eksik işlem"):
            kart_olc(OlcumUydusu(kayip="ecc_coz"))

    def test_sureler_pencereyi_doldurmazsa_reddedilir(self):
        with self.assertRaisesRegex(OlcumHatasi, "toplamı"):
            kart_olc(OlcumUydusu(tasklar=TASKLAR | {"IDLE": 20_000}))

    def test_olcum_programi_yuklu_degilse_soylenir(self):
        with self.assertRaisesRegex(OlcumHatasi, "raporu gelmedi"):
            kart_olc(SahteUydu())

    def test_akim_faydali_yuk_kanalindan_okunur(self):
        uydu = OlcumUydusu(korumali=False, akim_ua=5000)
        derleme, ornekler = akim_olc(YerIstasyonu(uydu, ANAHTAR, uydu.saat), 20)
        self.assertEqual(derleme.ad, "korumasiz")
        self.assertAlmostEqual(len(ornekler), 20, delta=1)
        self.assertEqual({ornek.akim_ua for ornek in ornekler}, {5000})


class EkYukGrafikleriTesti(unittest.TestCase):
    def setUp(self):
        gecici = tempfile.TemporaryDirectory()
        self.addCleanup(gecici.cleanup)
        self.klasor = Path(gecici.name)

    def _kaydet(self, ad, satirlar, **ayarlar):
        kaydet(self.klasor / ad, DeneyKimligi("D6", "deneme", 0, ayarlar or {"a": 1}), "abc1234", satirlar)
        return OlcumDosyasi(self.klasor / ad)

    def test_g6a_uretilir(self):
        self._kaydet(BellekGrafigi.kaynak, harita.oku(HARITA, "korumali"))
        self.assertTrue(BellekGrafigi().uret(self.klasor, self.klasor).exists())

    def test_g6b_iki_derlemeyi_karsilastirir(self):
        korumali = self._kaydet(IslemciGrafigi.kaynak, kart_olc(OlcumUydusu()).yukler)
        self._kaydet(KORUMASIZ_DOSYASI, kart_olc(OlcumUydusu(korumali=False)).yukler)
        self.assertAlmostEqual(sum(grup_yukleri(korumali).values()), 5.0)
        self.assertTrue(IslemciGrafigi().uret(self.klasor, self.klasor).exists())

    def test_g6b_tanimadigi_gorevi_gizlemez(self):
        yukler = kart_olc(OlcumUydusu(tasklar=TASKLAR | {"Yeni": 100, "IDLE": 28_400})).yukler
        with self.assertRaisesRegex(ValueError, "Yeni"):
            grup_yukleri(self._kaydet(IslemciGrafigi.kaynak, yukler))

    def test_t1_olcumun_kendi_suresini_cikarir(self):
        cevrimler = kart_olc(OlcumUydusu()).cevrimler
        olcum = self._kaydet(CevrimTablosu.kaynak, cevrimler, saat_hz=180_000_000, bolge_kelime=1024)
        self.assertEqual(hesapla(olcum)[0], ("tmr_yaz", "180 ± 0,5", "1,00", "1,10"))
        self.assertTrue(CevrimTablosu().uret(self.klasor, self.klasor).exists())


if __name__ == "__main__":
    unittest.main()
