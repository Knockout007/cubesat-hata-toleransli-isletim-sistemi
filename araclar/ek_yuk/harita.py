"""Linker'ın .map dosyasından her modülün Flash ve RAM kullanımını çıkarır (D6, G6a).

.map, programdaki her fonksiyonun ve değişkenin hangi kaynak dosyadan geldiğini ve kaç bayt tuttuğunu yazar.
Flash dosyaya göre paylaştırılır. RAM'in çoğu ise tek dosyada (uygulama.cpp) kurulan nesnelerdedir; onlar adlarına
göre paylaştırılır.
"""

import re
from collections import defaultdict
from dataclasses import dataclass, replace
from pathlib import Path

ECC = "ECC ve bellek taraması"
TMR = "TMR ve oylama"
WATCHDOG = "Watchdog"
EK_KORUMA = "Ek koruma"  # Yığın taşması, MPU ve aşırı akım (Faz 8).
SIFRELEME = "Şifreleme"
RTOS = "FreeRTOS"
DONANIM = "Donanım sürücüleri (HAL)"
UYGULAMA = "Alt sistemler ve haberleşme"
KUTUPHANE = "C kütüphanesi ve açılış"
ENJEKSIYON = "Hata enjeksiyonu"
OLCUM = "Ölçüm kodu"

HATA_TOLERANSI = (ECC, TMR, WATCHDOG, EK_KORUMA)  # Ek yükü hesaplanan mekanizmalar.
UCUSTA_OLMAYAN = (OLCUM, ENJEKSIYON)

DOSYALAR = {
    ECC: ("ecc_bellek", "hamming_secded", "bellek_tarayici", "bellek_tarama_task"),
    TMR: ("guc_oylayici_task", "karar_kanali"),
    WATCHDOG: ("denetleyici_task", "task_denetleyici", "reset_kaydi", "reset_driver", "stm32f4xx_hal_iwdg"),
    EK_KORUMA: ("mpu_driver", "yigin_izleyici", "asiri_akim_korumasi"),
    SIFRELEME: (
        *("aes", "block_cipher", "constant_time", "gcm", "platform_util"),
        *("guvenli_kanal", "paket_muhru", "nonce_sayaci", "donem_defteri", "komut_suzgeci", "flash_driver"),
    ),
    ENJEKSIYON: (
        *("hata_enjektoru_task", "hata_noktasi", "hata_hedefi", "bit_hatasi_ureteci", "enjeksiyon_komutu"),
        *("ecc_hakemi", "hakem_task", "latch_up_taklidi"),
    ),
    OLCUM: ("olcum_task",),
}
DOSYA_MODULU = {dosya: modul for modul, dosyalar in DOSYALAR.items() for dosya in dosyalar}

# Nesnenin adı -> (mekanizma, nesnenin ne kadarı mekanizmanın ek yükü). Kalanı alt sistemlerindir.
# Güç birimi tek kopya olsaydı da bir yığına ve nesneye gerek vardı: üçte ikisi ek yüktür. ECC'li kelime 8 bayttır,
# 4'ü verinin kendisidir. Oylayıcı bütünüyle TMR'a yazılır; ek yük olduğundan az değil, fazla görünür.
NESNELER = {
    "s_eccBolgesi": (ECC, 1 / 2),
    "s_eccBellek": (ECC, 1),
    "s_bellekTarayici": (ECC, 1),
    "s_bellekTarama": (ECC, 1),
    "s_bellekTaramaYigini": (ECC, 1),
    "s_gucYiginlari": (TMR, 2 / 3),
    "s_gucKopyalari": (TMR, 2 / 3),
    "s_gucOylayici": (TMR, 1),
    "s_oylayiciYigini": (TMR, 1),
    "s_kararKanali": (TMR, 1),
    "s_denetleyici": (WATCHDOG, 1),
    "s_denetleyiciYigini": (WATCHDOG, 1),
    "s_iwdg": (WATCHDOG, 1),
    "s_resetKaydi": (WATCHDOG, 1),
    "s_yedekBellek": (WATCHDOG, 1),
    "s_yiginIzleyici": (EK_KORUMA, 1),
    "s_kritikVeriKilidi": (EK_KORUMA, 1),
    "s_mpu": (EK_KORUMA, 1),
    "s_nonceSayaci": (SIFRELEME, 1),
    "s_donemDefteri": (SIFRELEME, 1),
    "s_isaretBellegi": (SIFRELEME, 1),
    "s_kanal": (SIFRELEME, 1),
    "s_hataNoktasi": (ENJEKSIYON, 1),
    "s_gucHataNoktalari": (ENJEKSIYON, 1),
    "s_latchUp": (ENJEKSIYON, 1),
    "s_olcum": (OLCUM, 1),
    "s_olcumYigini": (OLCUM, 1),
}

# Nesnenin içindeki sabit boylu ek koruma; .map nesneyi bölmediği için boyu burada yazılıdır. Önce bu ayrılır, kalanı
# yukarıdaki orana göre paylaştırılır. Yığınlarda rtos/task.hpp'deki YIGIN_KORUMA_KELIME'dir; ölçüm görevininki uçuşta
# olmadığı için ayrılmaz. Güç biriminde 60 baytı aşırı akım kayıtları, 88 baytı MPU bölgesinin hizalama boşluğudur.
YIGIN_KORUMASI = 128
EK_KORUMA_BAYTI = {
    "s_logYigini": YIGIN_KORUMASI,
    "s_durumYigini": YIGIN_KORUMASI,
    "s_ledYigini": YIGIN_KORUMASI,
    "s_bellekTaramaYigini": YIGIN_KORUMASI,
    "s_denetleyiciYigini": YIGIN_KORUMASI,
    "s_gucYiginlari": 3 * YIGIN_KORUMASI,
    "s_faydaliYukYigini": YIGIN_KORUMASI,
    "s_oylayiciYigini": YIGIN_KORUMASI,
    "s_haberlesmeYigini": YIGIN_KORUMASI,
    "s_korunanGuc": 60 + 88,
}

FLASH_BASI, FLASH_SONU = 0x0800_0000, 0x0808_0000
RAM_BASI, RAM_SONU = 0x2000_0000, 0x2002_0000
RAM_BOYU = RAM_SONU - RAM_BASI

BOLUM = re.compile(r"^(\.\S+|_\S+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)( load address)?")
PARCA = re.compile(r"^ (\S+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)(?: (.+))?$")
DOSYA_ADI = re.compile(r"([^/\\(]+?)(?:\.\w+)?\.(?:obj|o)\)?$")
METIN_PARCASI = re.compile(r"\.str\d+\.\d+$")
BIRLESMEDEN_ONCE = re.compile(r"^\s+0x([0-9a-f]+) \(size before relaxing\)")
NESNE_ADI = re.compile(r"\d(s_\w+?)E$")


class HaritaHatasi(Exception):
    """.map dosyası beklenen biçimde değil."""


@dataclass(frozen=True)
class ModulBoyu:
    derleme: str
    modul: str
    flash: int
    ram: int


@dataclass(frozen=True)
class Parca:
    """Linker'ın belleğe yerleştirdiği tek bir fonksiyon, değişken veya boşluk."""

    ad: str
    adres: int
    boy: float
    kaynak: str  # Boşluklarda boştur.


def oku(metin: str, derleme: str) -> list[ModulBoyu]:
    satirlar = _birlestir(metin.partition("Linker script and memory map")[2].splitlines())
    flash: dict[str, float] = defaultdict(float)
    ram: dict[str, float] = defaultdict(float)
    toplam_flash = toplam_ram = 0
    baslangic_degeri = False  # .data: RAM'de çalışır, ilk değerleri Flash'ta durur.
    metinler: list[Parca] = []
    metin_boyu = 0
    for satir in satirlar:
        if once := BIRLESMEDEN_ONCE.match(satir):
            # Linker aynı metinleri bir kez saklar ve hepsini ilk parçaya yazar; ötekiler yer tutmaz.
            metin_boyu += metinler[-1].boy
            metinler[-1] = replace(metinler[-1], boy=int(once[1], 16))
        elif bolum := BOLUM.match(satir):
            adres, boy = int(bolum[2], 16), int(bolum[3], 16)
            ramda = RAM_BASI <= adres < RAM_SONU
            baslangic_degeri = satir.startswith(".data")
            toplam_ram += boy if ramda else 0
            toplam_flash += boy if FLASH_BASI <= adres < FLASH_SONU or baslangic_degeri else 0
        elif (parca := _parca(satir)) is not None:
            if METIN_PARCASI.search(parca.ad):
                metinler.append(parca)
                continue
            if RAM_BASI <= parca.adres < RAM_SONU:
                _paylastir(ram, parca)
            if FLASH_BASI <= parca.adres < FLASH_SONU or baslangic_degeri:
                _paylastir(flash, parca)
    if not toplam_flash or not toplam_ram:
        raise HaritaHatasi("Flash veya RAM bölümü bulunamadı")
    # Birleşen metinlerin yeri, her dosyanın kendi metinlerinin uzunluğuyla orantılı paylaştırılır.
    ayri_boy = sum(parca.boy for parca in metinler)
    for parca in metinler:
        _paylastir(flash, replace(parca, boy=parca.boy * metin_boyu / ayri_boy))
    # Linker'ın hizalama boşlukları ve listelemediği birkaç bayt; toplam, arm-none-eabi-size ile aynı kalsın.
    flash[KUTUPHANE] += toplam_flash - sum(flash.values())
    ram[KUTUPHANE] += toplam_ram - sum(ram.values())
    return [ModulBoyu(derleme, m, round(flash[m]), round(ram[m])) for m in sorted({*flash, *ram})]


def dosyadan_oku(yol: Path, derleme: str) -> list[ModulBoyu]:
    return oku(yol.read_text(encoding="utf-8", errors="replace"), derleme)


def _birlestir(satirlar: list[str]) -> list[str]:
    """Uzun adlardan sonra adres ve boy alt satıra yazılır; ikisini tek satır yapar."""
    sonuc = []
    bekleyen = ""
    for satir in satirlar:
        if re.fullmatch(r" ?[._]\S+", satir):
            bekleyen = satir
            continue
        sonuc.append(f"{bekleyen} {satir.strip()}" if bekleyen else satir)
        bekleyen = ""
    return sonuc


def _parca(satir: str) -> Parca | None:
    if (eslesme := PARCA.match(satir)) is None:
        return None
    ad, adres, boy, kaynak = eslesme.groups()
    return Parca(ad, int(adres, 16), int(boy, 16), kaynak or "")


def _paylastir(boylar: dict[str, float], parca: Parca) -> None:
    eslesme = NESNE_ADI.search(parca.ad)
    nesne = eslesme[1] if eslesme else ""
    koruma = EK_KORUMA_BAYTI.get(nesne, 0)
    if koruma > parca.boy:
        raise HaritaHatasi(f"{nesne} {parca.boy} bayt, içindeki korumadan ({koruma}) küçük")
    kalan = parca.boy - koruma
    if koruma:
        boylar[EK_KORUMA] += koruma
    if nesne in NESNELER:
        modul, oran = NESNELER[nesne]
        boylar[modul] += kalan * oran
        boylar[UYGULAMA] += kalan * (1 - oran)
    else:
        boylar[_modul(parca.kaynak)] += kalan


def _modul(kaynak: str) -> str:
    if (dosya := DOSYA_ADI.search(kaynak)) and dosya[1] in DOSYA_MODULU:
        return DOSYA_MODULU[dosya[1]]
    if "libfreertos" in kaynak:
        return RTOS
    if "STM32_Drivers.dir" in kaynak or "stm32cubemx" in kaynak or "_driver.cpp" in kaynak:
        return DONANIM
    if "libkupuydu" in kaynak or "kupuydu_ucus.dir" in kaynak and "startup_" not in kaynak:
        return UYGULAMA
    return KUTUPHANE
