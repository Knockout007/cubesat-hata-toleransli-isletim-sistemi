/**
 * @file    uygulama.cpp
 * @brief   Nesneleri ve görevleri kurup FreeRTOS'u başlatan dosya.
 *
 * @details Tüm görevlerin öncelikleri, yığın boyları ve zaman aşımları burada, tek yerde görünür.
 *
 * @gereksinim G-01, G-07
 * @bagimlilik platform/stm32f4, hata_tolerans/denetleyici_task.hpp, rtos/log_task.hpp, FreeRTOS
 */
#include "platform/stm32f4/uygulama.h"

#include "anahtar_yerel.hpp"

#include "alt_sistemler/faydali_yuk/faydali_yuk_task.hpp"
#include "alt_sistemler/guc/guc_oylayici_task.hpp"
#include "alt_sistemler/guc/guc_task.hpp"
#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "alt_sistemler/guc/karar_kanali.hpp"
#include "alt_sistemler/haberlesme/haberlesme_task.hpp"
#include "driver/bmp180_driver.hpp"
#include "driver/ina3221_driver.hpp"
#include "enjeksiyon/ecc_hakemi.hpp"
#include "enjeksiyon/hakem_task.hpp"
#include "enjeksiyon/hata_enjektoru_task.hpp"
#include "enjeksiyon/hata_noktasi.hpp"
#include "enjeksiyon/latch_up_taklidi.hpp"
#include "guvenlik/donem_defteri.hpp"
#include "guvenlik/guvenli_kanal.hpp"
#include "guvenlik/nonce_sayaci.hpp"
#include "hata_tolerans/bellek_tarama_task.hpp"
#include "hata_tolerans/bellek_tarayici.hpp"
#include "hata_tolerans/denetleyici_task.hpp"
#include "hata_tolerans/ecc_bellek.hpp"
#include "hata_tolerans/hamming_secded.hpp"
#include "hata_tolerans/koruma.hpp"
#include "hata_tolerans/korunan_bellek_kilidi.hpp"
#include "hata_tolerans/reset_kaydi.hpp"
#include "ortak/dogrula.hpp"
#include "ortak/satir_yazici.hpp"
#include "platform/stm32f4/deneme_tasklari.hpp"
#include "platform/stm32f4/flash_driver.hpp"
#include "platform/stm32f4/gpio_driver.hpp"
#include "platform/stm32f4/i2c_driver.hpp"
#include "platform/stm32f4/iwdg_driver.hpp"
#include "platform/stm32f4/mpu_bolgesi.hpp"
#include "platform/stm32f4/mpu_driver.hpp"
#include "platform/stm32f4/olcum_task.hpp"
#include "platform/stm32f4/reset_driver.hpp"
#include "platform/stm32f4/uart_driver.hpp"
#include "rtos/bayt_kanali.hpp"
#include "rtos/gecikme.hpp"
#include "rtos/kritik_bolge.hpp"
#include "rtos/log_task.hpp"
#include "rtos/paylasilan_i2c.hpp"
#include "rtos/paylasilan_uart.hpp"
#include "rtos/yigin_izleyici.hpp"
#include "telemetri/paket.hpp"
#include "telemetri/telemetri_kuyrugu.hpp"

#include "main.h"

#include <FreeRTOS.h>
#include <task.h>

#include <array>
#include <cstdint>

// main.c'de CubeMX'in oluşturduğu donanım nesneleri.
extern "C" UART_HandleTypeDef huart2;
extern "C" I2C_HandleTypeDef hi2c1;
extern "C" TIM_HandleTypeDef htim5;

namespace
{

using kupuydu::DogrulamaKaydi;
using kupuydu::SatirYazici;
using kupuydu::Sonuc;
using kupuydu::alt_sistemler::FaydaliYukTask;
using kupuydu::alt_sistemler::GucModu;
using kupuydu::alt_sistemler::GucOylayiciTask;
using kupuydu::alt_sistemler::GucTask;
using kupuydu::alt_sistemler::GucYonetimi;
using kupuydu::alt_sistemler::HaberlesmeTask;
using kupuydu::alt_sistemler::KararKanali;
using kupuydu::alt_sistemler::YukAnahtarlari;
using kupuydu::driver::Bmp180Driver;
using kupuydu::driver::Ina3221Driver;
using kupuydu::enjeksiyon::HataNoktasi;
using kupuydu::enjeksiyon::YasakBolge;
using kupuydu::guvenlik::DonemDefteri;
using kupuydu::guvenlik::GuvenliKanal;
using kupuydu::guvenlik::NonceSayaci;
using kupuydu::hata_tolerans::AcilisDurumu;
using kupuydu::hata_tolerans::BellekTaramaTask;
using kupuydu::hata_tolerans::BellekTarayici;
using kupuydu::hata_tolerans::DenetleyiciTask;
using kupuydu::hata_tolerans::EccBellek;
using kupuydu::hata_tolerans::KodKelimesi;
using kupuydu::hata_tolerans::KorunanBellekKilidi;
using kupuydu::hata_tolerans::ResetKaydi;
using kupuydu::hata_tolerans::ResetNedeni;
using kupuydu::rtos::BaytKanali;
using kupuydu::rtos::Gecikme;
using kupuydu::rtos::KritikBolge;
using kupuydu::rtos::LogTask;
using kupuydu::rtos::PaylasilanI2c;
using kupuydu::rtos::PaylasilanUart;
using kupuydu::rtos::Task;
using kupuydu::rtos::TaskYigini;
using kupuydu::rtos::YiginIzleyici;
using kupuydu::stm32f4::DurumTask;
using kupuydu::stm32f4::FlashIsaretBellegi;
using kupuydu::stm32f4::GpioDriver;
using kupuydu::stm32f4::I2cDriver;
using kupuydu::stm32f4::IwdgDriver;
using kupuydu::stm32f4::LedTask;
using kupuydu::stm32f4::MpuDriver;
using kupuydu::stm32f4::MpuHizali;
using kupuydu::stm32f4::RtcYedekBellek;
using kupuydu::stm32f4::UartDriver;
using kupuydu::telemetri::TelemetriKuyrugu;

// Sayı büyüdükçe öncelik artar; 0 boşta görevinindir.
constexpr UBaseType_t LOG_ONCELIGI = 1U;
constexpr UBaseType_t BELLEK_TARAMA_ONCELIGI = 1U; // Tarama gecikebilir, öteki görevler bekletilmez.
constexpr UBaseType_t DURUM_ONCELIGI = 2U;
constexpr UBaseType_t HABERLESME_ONCELIGI = 2U;
constexpr UBaseType_t FAYDALI_YUK_ONCELIGI = 2U;
constexpr UBaseType_t LED_ONCELIGI = 3U;
constexpr UBaseType_t GUC_ONCELIGI = 3U;
constexpr UBaseType_t OYLAYICI_ONCELIGI = 4U; // Kilitlenen bir kopya oylamayı durduramasın.
constexpr UBaseType_t DENETLEYICI_ONCELIGI = configMAX_PRIORITIES - 1U;

// Üç periyot: tek bir gecikme yanlış alarm vermesin. LED'in önceliği yüksek olduğu için süresi daha kısadır
// (K-022).
constexpr uint32_t GUC_ZAMAN_ASIMI_MS = 1500U;
constexpr uint32_t OYLAYICI_ZAMAN_ASIMI_MS = 1200U; // Altındaki görevlerden önce fark edilmeli.
constexpr uint32_t LED_ZAMAN_ASIMI_MS = 3U * LedTask::PERIYOT_MS;
constexpr uint32_t FAYDALI_YUK_ZAMAN_ASIMI_MS = 3U * FaydaliYukTask::PERIYOT_MS;
constexpr uint32_t HABERLESME_ZAMAN_ASIMI_MS = 3U * HaberlesmeTask::PERIYOT_MS;
constexpr uint32_t DURUM_ZAMAN_ASIMI_MS = 3U * DurumTask::PERIYOT_MS;
// Periyodu kısadır ama en düşük önceliktedir: üstündeki kilitlenen görevden sonra fark edilmeli (K-022).
constexpr uint32_t BELLEK_TARAMA_ZAMAN_ASIMI_MS = DURUM_ZAMAN_ASIMI_MS + 1000U;
static_assert(OYLAYICI_ZAMAN_ASIMI_MS < GUC_ZAMAN_ASIMI_MS);
static_assert(OYLAYICI_ZAMAN_ASIMI_MS < LED_ZAMAN_ASIMI_MS);
static_assert(GucTask::GIRDI_BEKLEME_MS < GUC_ZAMAN_ASIMI_MS);
static_assert(GUC_ZAMAN_ASIMI_MS < FAYDALI_YUK_ZAMAN_ASIMI_MS);
static_assert(GUC_ZAMAN_ASIMI_MS < HABERLESME_ZAMAN_ASIMI_MS);
static_assert(LED_ZAMAN_ASIMI_MS < FAYDALI_YUK_ZAMAN_ASIMI_MS);
static_assert(LED_ZAMAN_ASIMI_MS < HABERLESME_ZAMAN_ASIMI_MS);
static_assert(LED_ZAMAN_ASIMI_MS < DURUM_ZAMAN_ASIMI_MS);

// Arka arkaya gelen en uzun iki çerçeve beklemeye sığar.
static_assert(UartDriver::ALMA_KUYRUGU_BOYU >= (2U * kupuydu::telemetri::Cerceve::kapasite()));

constexpr uint32_t KARARLI_SURE_MS = 60'000U; // K-023

constexpr uint32_t YIGIN_KELIME = 256U;
TaskYigini<YIGIN_KELIME> s_logYigini;
TaskYigini<YIGIN_KELIME> s_durumYigini;
TaskYigini<YIGIN_KELIME> s_ledYigini;
TaskYigini<YIGIN_KELIME> s_bellekTaramaYigini;
TaskYigini<YIGIN_KELIME> s_denetleyiciYigini;
std::array<TaskYigini<YIGIN_KELIME>, KararKanali::KOPYA_SAYISI> s_gucYiginlari;
// Sensör okuyan görevlerde driver, I2C ve HAL iç içe çağrılır.
TaskYigini<2U * YIGIN_KELIME> s_faydaliYukYigini;
TaskYigini<2U * YIGIN_KELIME> s_oylayiciYigini;
TaskYigini<4U * YIGIN_KELIME> s_haberlesmeYigini; // AES-GCM ara değerlerini ve paketleri yığında tutar.

UartDriver s_uart(huart2);
PaylasilanUart s_ortakUart(s_uart); // Görevler portu yalnızca bunun üzerinden kullanır.
I2cDriver s_i2cHatti(hi2c1);
PaylasilanI2c s_i2c(s_i2cHatti); // Görevler hatta yalnızca bunun üzerinden erişir.
Gecikme s_gecikme;
Ina3221Driver s_gucOlcer(s_i2c);
Bmp180Driver s_cevreSensoru(s_i2c, s_gecikme);
GpioDriver s_radyoYuku(YUK_RADYO_GPIO_Port, YUK_RADYO_Pin);
GpioDriver s_isiticiYuku(YUK_ISITICI_GPIO_Port, YUK_ISITICI_Pin);
GpioDriver s_faydaliYukPini(YUK_FAYDALI_GPIO_Port, YUK_FAYDALI_Pin);
YukAnahtarlari s_yukler(s_radyoYuku, s_isiticiYuku, s_faydaliYukPini);
KritikBolge s_kritikBolge;
#if defined(KUPUYDU_HATA_ENJEKSIYONU)
kupuydu::enjeksiyon::LatchUpTaklidi s_latchUp(s_gucOlcer, {&s_radyoYuku, &s_isiticiYuku, &s_faydaliYukPini});
constexpr kupuydu::driver::IGucOlcer& GUC_OLCER = s_latchUp;
#else
constexpr kupuydu::driver::IGucOlcer& GUC_OLCER = s_gucOlcer;
#endif
constexpr MpuDriver s_mpu(sizeof(MpuHizali<GucYonetimi>));
KorunanBellekKilidi s_kritikVeriKilidi(s_kritikBolge, s_mpu);
// Güç kararının bütün verileri (mod, sınır, yük isteği, batarya) yalnızca bu kilit tutulurken yazılabilir
// (K-052).
MpuHizali<GucYonetimi> s_korunanGuc{GucYonetimi(GUC_OLCER, s_yukler, s_kritikVeriKilidi)};
GucYonetimi& s_guc = s_korunanGuc.nesne;
GpioDriver s_yesilLed(LED_YESIL_GPIO_Port, LED_YESIL_Pin);
IwdgDriver s_iwdg;
RtcYedekBellek s_yedekBellek;
ResetKaydi s_resetKaydi(s_yedekBellek);
FlashIsaretBellegi s_isaretBellegi;
DonemDefteri s_donemDefteri(s_isaretBellegi);
NonceSayaci s_nonceSayaci(s_donemDefteri);
constexpr GuvenliKanal s_kanal(kupuydu::stm32f4::ANAHTAR); // Sabit olduğu için RAM'de değil Flash'ta durur.
LogTask s_log(s_ortakUart, LOG_ONCELIGI, s_logYigini);

// Kaybolan kelimenin yerine ne yazılacağını ve deneyde neyin doğru olduğunu bu desen belirler.
uint32_t eccDeseni(uint32_t sira) noexcept
{
    return 0xC0DE0000U ^ (sira * 0x01010101U);
}

constexpr uint32_t ECC_KELIME_SAYISI = 1024U; // D2'nin ölçtüğü boy.
std::array<KodKelimesi, ECC_KELIME_SAYISI> s_eccBolgesi{};
EccBellek s_eccBellek(s_eccBolgesi.data(), ECC_KELIME_SAYISI, s_kritikBolge);
BellekTarayici s_bellekTarayici(s_eccBolgesi.data(), ECC_KELIME_SAYISI, s_kritikBolge);
BellekTaramaTask s_bellekTarama(BELLEK_TARAMA_ONCELIGI, s_bellekTaramaYigini, s_bellekTarayici, s_eccBellek,
                                &eccDeseni, s_log);
DurumTask s_durum(DURUM_ONCELIGI, s_durumYigini, s_log);
TelemetriKuyrugu s_telemetriKuyrugu;
YiginIzleyici s_yiginIzleyici;
FaydaliYukTask s_faydaliYuk(FAYDALI_YUK_ONCELIGI, s_faydaliYukYigini, s_guc, s_cevreSensoru,
                            s_telemetriKuyrugu);

#if defined(KUPUYDU_HATA_ENJEKSIYONU)
// Kelimeyi kendi değeriyle yazar: koruma çalışmıyorsa deney kartı bozmaz, yalnızca "engellenmedi" der.
void yasakYaz(YasakBolge bolge) noexcept
{
    constexpr uint32_t KELIME_HIZASI = 3U; // Fonksiyon adresinin en alt biti komut kümesini gösterir.
    const uint32_t adres = (bolge == YasakBolge::KOD) ? reinterpret_cast<uint32_t>(&uygulamayiBaslat)
                                                      : reinterpret_cast<uint32_t>(&s_korunanGuc);
    auto* const kelime = reinterpret_cast<volatile uint32_t*>(adres & ~KELIME_HIZASI);
    const uint32_t deger = *kelime;
    *kelime = deger;
}
HataNoktasi s_hataNoktasi(s_log, &yasakYaz);
#else
HataNoktasi s_hataNoktasi(s_log);
#endif
std::array<HataNoktasi, KararKanali::KOPYA_SAYISI> s_gucHataNoktalari{HataNoktasi(s_log), HataNoktasi(s_log),
                                                                      HataNoktasi(s_log)};
KararKanali s_kararKanali;
std::array<GucTask, KararKanali::KOPYA_SAYISI> s_gucKopyalari{
    GucTask("Guc1", 0U, GUC_ONCELIGI, s_gucYiginlari[0], s_kararKanali, s_gucHataNoktalari[0]),
    GucTask("Guc2", 1U, GUC_ONCELIGI, s_gucYiginlari[1], s_kararKanali, s_gucHataNoktalari[1]),
    GucTask("Guc3", 2U, GUC_ONCELIGI, s_gucYiginlari[2], s_kararKanali, s_gucHataNoktalari[2])};
GucOylayiciTask s_gucOylayici(OYLAYICI_ONCELIGI, s_oylayiciYigini, s_guc, s_kararKanali, s_log);
LedTask s_led(LED_ONCELIGI, s_ledYigini, s_yesilLed, s_log, s_hataNoktasi);
DenetleyiciTask s_denetleyici(DENETLEYICI_ONCELIGI, s_denetleyiciYigini, s_iwdg, s_log, s_resetKaydi,
                              KARARLI_SURE_MS);

#if !defined(KUPUYDU_HATA_ENJEKSIYONU)
HaberlesmeTask s_haberlesme(HABERLESME_ONCELIGI, s_haberlesmeYigini,
                            {s_uart, s_ortakUart, s_guc, s_telemetriKuyrugu, s_kanal, s_nonceSayaci,
                             s_yiginIzleyici, nullptr});
#else
BaytKanali s_enjektorKanali;
HaberlesmeTask s_haberlesme(HABERLESME_ONCELIGI, s_haberlesmeYigini,
                            {s_uart, s_ortakUart, s_guc, s_telemetriKuyrugu, s_kanal, s_nonceSayaci,
                             s_yiginIzleyici, &s_enjektorKanali});

void hardFaultUret() noexcept
{
    __asm volatile(
        "udf #0"); // Tanımsız komut: işlemci HardFault'a düşer ve orada kalır, kartı IWDG resetler.
}

constexpr UBaseType_t ENJEKTOR_ONCELIGI = 1U;
TaskYigini<YIGIN_KELIME> s_enjektorYigini;
kupuydu::enjeksiyon::EccHedefi s_eccHedefi(s_eccBolgesi.data(), ECC_KELIME_SAYISI, s_kritikBolge);
kupuydu::enjeksiyon::KritikDegiskenler s_kritikDegiskenler(s_guc, s_kritikVeriKilidi);
kupuydu::enjeksiyon::HataEnjektoruTask
    s_enjektor(ENJEKTOR_ONCELIGI, s_enjektorYigini, s_enjektorKanali, s_log,
               {s_hataNoktasi,
                s_denetleyici,
                s_resetKaydi,
                {&s_gucHataNoktalari[0], &s_gucHataNoktalari[1], &s_gucHataNoktalari[2]},
                {&s_eccHedefi, &s_kritikDegiskenler},
                s_latchUp,
                &hardFaultUret});

constexpr UBaseType_t HAKEM_ONCELIGI = 1U;
TaskYigini<YIGIN_KELIME> s_hakemYigini;
kupuydu::enjeksiyon::EccHakemi s_eccHakemi(s_eccBolgesi.data(), ECC_KELIME_SAYISI, &eccDeseni, s_kritikBolge);
kupuydu::enjeksiyon::HakemTask s_hakem(HAKEM_ONCELIGI, s_hakemYigini, s_eccHakemi, s_kritikDegiskenler,
                                       s_log);
#endif

#if defined(KUPUYDU_OLCUM)
constexpr UBaseType_t OLCUM_ONCELIGI = 1U;
TaskYigini<4U * YIGIN_KELIME> s_olcumYigini; // AES-GCM ara değerlerini yığında tutar.
kupuydu::stm32f4::OlcumTask s_olcum(OLCUM_ONCELIGI, s_olcumYigini, s_log, s_eccBolgesi.data(),
                                    ECC_KELIME_SAYISI, s_kritikBolge);
#endif

// Açılış nedenini ve sayaçları yazar. FreeRTOS'tan önce çağrıldığı için satır doğrudan seri porta gider.
void acilisiYaz(ResetNedeni neden, const AcilisDurumu& acilis)
{
    SatirYazici satir;
    satir.metin("[acilis] neden ")
        .metin(kupuydu::hata_tolerans::resetNedeniAdi(neden))
        .metin(", boot ")
        .sayi(acilis.bootSayisi)
        .metin(", hizli reset ")
        .sayi(acilis.hizliResetSayisi)
        .metin("/")
        .sayi(ResetKaydi::HIZLI_RESET_SINIRI)
        .metin(acilis.guvenliMod ? ", GUVENLI MOD\r\n" : ", normal mod\r\n");
    static_cast<void>(s_uart.gonder(reinterpret_cast<const uint8_t*>(satir.veri()), satir.uzunluk()));
}

// Hangi korumaların derlendiğini bildirir. Deney betiği yapılandırmayı varsaymaz, buradan okur.
void korumalariYaz()
{
    namespace koruma = kupuydu::hata_tolerans::koruma;
    SatirYazici satir;
    satir.metin("[acilis] koruma tmr ")
        .sayi(koruma::TMR ? 1U : 0U)
        .metin(", ecc ")
        .sayi(koruma::ECC ? 1U : 0U)
        .metin(", watchdog ")
        .sayi(koruma::YAZILIM_WATCHDOG ? 1U : 0U)
        .metin("\r\n");
    static_cast<void>(s_uart.gonder(reinterpret_cast<const uint8_t*>(satir.veri()), satir.uzunluk()));
}

// Paket sayacı her açılışta yeni bir dönemden sürer. Açılamazsa kart yine çalışır; ilk pakette yeniden
// denenir.
void paketSayaciniBaslat()
{
    uint32_t donem = 0U;
    SatirYazici satir;
    if (s_nonceSayaci.yeniDonem(donem) == Sonuc::BASARILI)
    {
        satir.metin("[acilis] paket sayaci donemi ").sayi(donem).metin("\r\n");
    }
    else
    {
        satir.metin("[acilis] paket sayaci donemi acilamadi\r\n");
    }
    static_cast<void>(s_uart.gonder(reinterpret_cast<const uint8_t*>(satir.veri()), satir.uzunluk()));
}

// Kart bir okumanın ortasında resetlendiyse sensör hattı tutuyor olabilir; bu yüzden her açılışta kurtarılır.
void i2cHattiniHazirla()
{
    const bool hazir = s_i2cHatti.kurtar() == Sonuc::BASARILI;
    SatirYazici satir;
    satir.metin(hazir ? "[acilis] i2c hatti hazir\r\n"
                      : "[acilis] i2c hatti 0'da takili, kablolari kontrol et\r\n");
    static_cast<void>(s_uart.gonder(reinterpret_cast<const uint8_t*>(satir.veri()), satir.uzunluk()));
}

void bellegiKoru()
{
    const bool korunuyor = s_mpu.baslat(&s_korunanGuc) == Sonuc::BASARILI;
    SatirYazici satir;
    satir.metin(korunuyor ? "[acilis] bellek korumasi acik\r\n" : "[acilis] bellek korumasi acilamadi\r\n");
    static_cast<void>(s_uart.gonder(reinterpret_cast<const uint8_t*>(satir.veri()), satir.uzunluk()));
}

// Başlayan her görevin kalan yığını telemetriye girer.
void goreviBaslat(Task& task)
{
    KUPUYDU_DOGRULA(s_yiginIzleyici.ekle(task) == Sonuc::BASARILI);
    KUPUYDU_DOGRULA(task.baslat() == Sonuc::BASARILI);
}

// Güç birimi güvenli modda da çalışır.
void gucBiriminiBaslat()
{
    s_kararKanali.kur();
    KUPUYDU_DOGRULA(s_denetleyici.izle(s_gucOylayici, OYLAYICI_ZAMAN_ASIMI_MS) == Sonuc::BASARILI);
    goreviBaslat(s_gucOylayici);
    for (uint32_t i = 0U; i < KararKanali::CALISAN_KOPYA; ++i)
    {
        GucTask& kopya = s_gucKopyalari[i];
        KUPUYDU_DOGRULA(s_denetleyici.izle(kopya, GUC_ZAMAN_ASIMI_MS) == Sonuc::BASARILI);
        goreviBaslat(kopya);
    }
}

void dogrulamaHatasiniYaz(const char* kosul, const char* dosya, uint32_t satir)
{
    SatirYazici numara;
    numara.sayi(satir);
    s_uart.acilGonder("\r\n[HATA] ");
    s_uart.acilGonder(kosul);
    s_uart.acilGonder(" @ ");
    s_uart.acilGonder(dosya);
    s_uart.acilGonder(":");
    // SatirYazici sonlandırıcı koymaz; boş yerleri sıfır olduğu için kısa bir sayı güvenle metin sayılır.
    s_uart.acilGonder(numara.veri());
    s_uart.acilGonder("\r\n");
}

} // namespace

extern "C" void uygulamayiBaslat(void)
{
    DogrulamaKaydi::bildiriciAyarla(&dogrulamaHatasiniYaz);
    KUPUYDU_DOGRULA(HAL_TIM_Base_Start(&htim5) == HAL_OK);

    // FreeRTOS'un ilk çağrısından önce yazılır: o çağrıdan görevler başlayana kadar kesmeler kapalı kalır ve
    // HAL'in zaman aşımı saati işlemez.
    static constexpr char MERHABA[] = "\r\nmerhaba, kup uydu yazilimi basliyor\r\n";
    static_cast<void>(s_uart.gonder(reinterpret_cast<const uint8_t*>(MERHABA), sizeof(MERHABA) - 1U));

    const ResetNedeni neden = kupuydu::stm32f4::resetNedeniniAl();
    const AcilisDurumu acilis = s_resetKaydi.acilisiKaydet(neden);
    acilisiYaz(neden, acilis);
    korumalariYaz();
    paketSayaciniBaslat();
    i2cHattiniHazirla();
    bellegiKoru();
    if (acilis.guvenliMod)
    {
        s_guc.sinirla(GucModu::GUVENLI);
    }

    s_log.kuyruguKur();
    KUPUYDU_DOGRULA(s_denetleyici.izle(s_durum, DURUM_ZAMAN_ASIMI_MS) == Sonuc::BASARILI);

    goreviBaslat(s_log);
    goreviBaslat(s_durum);
    s_uart.almayiBaslat();
#if defined(KUPUYDU_HATA_ENJEKSIYONU)
    s_enjektorKanali.kur();
    goreviBaslat(s_enjektor);
#endif

#if defined(KUPUYDU_OLCUM)
    goreviBaslat(s_olcum);
#endif

    gucBiriminiBaslat();
    s_telemetriKuyrugu.kur();
    KUPUYDU_DOGRULA(s_denetleyici.izle(s_faydaliYuk, FAYDALI_YUK_ZAMAN_ASIMI_MS) == Sonuc::BASARILI);
    goreviBaslat(s_faydaliYuk);
    KUPUYDU_DOGRULA(s_denetleyici.izle(s_haberlesme, HABERLESME_ZAMAN_ASIMI_MS) == Sonuc::BASARILI);
    goreviBaslat(s_haberlesme);

    // Güvenli modda da taranır; yoksa bellekte hatalar birikirdi.
    s_bellekTarama.bellegiDoldur();
    KUPUYDU_DOGRULA(s_denetleyici.izle(s_bellekTarama, BELLEK_TARAMA_ZAMAN_ASIMI_MS) == Sonuc::BASARILI);
    goreviBaslat(s_bellekTarama);
#if defined(KUPUYDU_HATA_ENJEKSIYONU)
    goreviBaslat(s_hakem); // Doldurulmamış bölgeyi bozuk saymasın.
#endif

    // Güvenli modda yalnızca vazgeçilmez görevler çalışır: güç birimi ve haberleşme açık, LED görevi
    // kapalıdır. Faydalı yük
    // görevi başlar ama GUVENLI modda ölçüm yapmaz.
    if (!acilis.guvenliMod)
    {
        KUPUYDU_DOGRULA(s_denetleyici.izle(s_led, LED_ZAMAN_ASIMI_MS) == Sonuc::BASARILI);
        goreviBaslat(s_led);
    }
    goreviBaslat(s_denetleyici);

    vTaskStartScheduler();

    KUPUYDU_DOGRULA(false); // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}

// Standart kütüphanenin abort()'unun yerini alır. O, yalnızca çağıran görevi döngüye sokar; denetleyici
// çalışmayı ve IWDG'yi beslemeyi sürdürürdü. Kesmeler kapanınca her şey durur ve IWDG kartı resetler.
extern "C" [[noreturn]] void abort(void)
{
    __disable_irq();
    for (;;)
    {
    }
}

// FreeRTOS'un kendi denetimleri (configASSERT) aynı hata kaydına düşer.
extern "C" void freertosDogrulamaHatasi(const char* dosya, uint32_t satir)
{
    DogrulamaKaydi::bildir("configASSERT", dosya, satir);
    DogrulamaKaydi::durdur();
}

extern "C" void vApplicationStackOverflowHook(TaskHandle_t task, char* taskAdi)
{
    if (s_denetleyici.yiginTasti(task))
    {
        return;
    }
    // Komşu bellek bozulmuş olabilir veya görev tek başına başlatılamıyor; devam etmek güvenli değil.
    DogrulamaKaydi::bildir("yigin tasmasi", taskAdi, 0U);
    DogrulamaKaydi::durdur();
}

extern "C" void bellekIhlaliniIsle(void)
{
    const kupuydu::stm32f4::BellekErisimHatasi hata = MpuDriver::hatayiAl();
    // Zamanlayıcı durdurulmuşken görev değiştirilemez, ihlal eden görev aynı komutu yineler dururdu.
    if (hata.gorevKurtarilabilir && (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) &&
        s_denetleyici.bellekIhlaliOldu(xTaskGetCurrentTaskHandle(), {hata.adres, hata.komut}))
    {
        portYIELD_FROM_ISR(pdTRUE); // İşleyiciden göreve değil denetleyiciye dönülür.
        return;
    }
    SatirYazici satir;
    satir.metin("adres ").onaltilik(hata.adres).metin(", komut ").onaltilik(hata.komut);
    // SatirYazici'nin boş yerleri sıfırdır, kısa satır güvenle metin sayılır.
    DogrulamaKaydi::bildir("bellek ihlali", satir.veri(), 0U);
    DogrulamaKaydi::durdur();
}

extern "C" uint32_t calismaSuresiUs(void)
{
    return htim5.Instance->CNT;
}
