/**
 * @file    test_paylasilan_i2c.cpp
 * @brief   Görevlerin tek I2C hattını paylaşmasını gerçek FreeRTOS üzerinde dener (PC).
 *
 * @details Senaryo sırayla: iki görev hattı durmadan kullanır; hat zaman aşımı verir; görevlerden biri
 *          aktarımın ortasında yeniden başlatılır; hattın sahibi hiç bırakmaz.
 */
#include "rtos_test_ortak.hpp"

#include "driver/i_i2c.hpp"
#include "rtos/paylasilan_i2c.hpp"
#include "rtos/task.hpp"

#include <atomic>

using kupuydu::Sonuc;
using kupuydu::driver::II2c;
using kupuydu::rtos::PaylasilanI2c;
using kupuydu::rtos::Task;
using kupuydu::rtos::TaskYigini;
using rtos_test::bekle;

namespace
{

constexpr uint32_t AKTARIM_MS = 3U;
constexpr uint32_t GOZLEM_MS = 500U;
constexpr uint32_t BIRAKMA_MS = 100U;
constexpr uint8_t ADRES = 0x40U;

// Her aktarım birkaç ms sürer ve bu sırada başka görev çalışabilir; çakışma olursa sayılır.
class YavasHat final : public II2c
{
  public:
    Sonuc oku(uint8_t, uint8_t, uint8_t*, uint32_t) noexcept override
    {
        if (icerideki.fetch_add(1U) != 0U)
        {
            ++cakisma;
        }
        do
        {
            vTaskDelay(pdMS_TO_TICKS(AKTARIM_MS));
        } while (takili);
        icerideki.fetch_sub(1U);
        return sonrakiSonuc.exchange(Sonuc::BASARILI);
    }

    Sonuc yaz(uint8_t, uint8_t, const uint8_t*, uint32_t) noexcept override { return Sonuc::BASARILI; }

    Sonuc kurtar() noexcept override
    {
        icerideki = 0U; // Yarım kalan aktarım iptal edildi.
        ++kurtarma;
        return Sonuc::BASARILI;
    }

    std::atomic<uint32_t> icerideki{0U};
    std::atomic<uint32_t> cakisma{0U};
    std::atomic<uint32_t> kurtarma{0U};
    std::atomic<bool> takili{false};
    std::atomic<Sonuc> sonrakiSonuc{Sonuc::BASARILI};
};

YavasHat s_hat;
PaylasilanI2c s_i2c(s_hat);

class OkuyanTask final : public Task
{
  public:
    template <std::size_t KELIME>
    OkuyanTask(const char* ad, UBaseType_t oncelik, TaskYigini<KELIME>& yigin) noexcept
        : Task(ad, oncelik, yigin)
    {
    }

    std::atomic<bool> calissin{true};
    std::atomic<uint32_t> basarili{0U};
    std::atomic<uint32_t> basarisiz{0U};

  private:
    void calis() noexcept override
    {
        for (;;)
        {
            if (calissin)
            {
                uint8_t veri = 0U;
                const bool oldu = s_i2c.oku(ADRES, 0U, &veri, 1U) == Sonuc::BASARILI;
                ++(oldu ? basarili : basarisiz);
            }
            vTaskDelay(1U);
        }
    }
};

constexpr uint32_t YIGIN_KELIME = 512U;
TaskYigini<YIGIN_KELIME> s_yuksekYigini;
TaskYigini<YIGIN_KELIME> s_dusukYigini;
TaskYigini<YIGIN_KELIME> s_hakemYigini;
OkuyanTask s_yuksek("Yuksek", 3U, s_yuksekYigini);
OkuyanTask s_dusuk("Dusuk", 2U, s_dusukYigini);

class HakemTask final : public Task
{
  public:
    HakemTask() noexcept : Task("Hakem", 4U, s_hakemYigini) {}

  private:
    void calis() noexcept override
    {
        vTaskDelay(pdMS_TO_TICKS(GOZLEM_MS));
        bekle((s_yuksek.basarili > 0U) && (s_dusuk.basarili > 0U), "Iki gorev de hatti kullanabildi");
        bekle(s_hat.cakisma == 0U, "Aktarimlar ust uste binmedi");
        bekle((s_yuksek.basarisiz == 0U) && (s_dusuk.basarisiz == 0U), "Sira beklerken okuma kaybolmadi");
        bekle(s_hat.kurtarma == 0U, "Sorun yokken hat kurtarilmadi");

        s_hat.sonrakiSonuc = Sonuc::ZAMAN_ASIMI;
        vTaskDelay(pdMS_TO_TICKS(BIRAKMA_MS));
        bekle(s_hat.kurtarma == 1U, "Zaman asimindan sonra hat kurtarildi");
        bekle((s_yuksek.basarisiz + s_dusuk.basarisiz) == 1U, "Hata yalnizca bir okumayi etkiledi");

        yenidenBaslatmayiDene();
        birakmayanSahibiDene();
        rtos_test::programiBitir();
    }

    static void yenidenBaslatmayiDene()
    {
        s_yuksek.calissin = false;
        vTaskDelay(pdMS_TO_TICKS(BIRAKMA_MS));
        s_hat.takili = true;
        vTaskDelay(pdMS_TO_TICKS(BIRAKMA_MS));
        bekle(s_hat.icerideki == 1U, "Dusuk oncelikli gorev aktarimin ortasinda");

        const uint32_t kurtarma = s_hat.kurtarma;
        const uint32_t basarili = s_dusuk.basarili;
        s_hat.takili = false;
        bekle(s_dusuk.yenidenBaslat() == Sonuc::BASARILI, "Gorev aktarimin ortasinda yeniden baslatildi");
        s_yuksek.calissin = true;
        const uint32_t yuksekBasarili = s_yuksek.basarili;
        vTaskDelay(pdMS_TO_TICKS(GOZLEM_MS));
        bekle(s_hat.kurtarma == kurtarma + 1U, "Yarim kalan aktarim icin hat bir kez kurtarildi");
        bekle(s_dusuk.basarili > basarili, "Yeniden baslayan gorev hatti kullanabildi");
        bekle(s_yuksek.basarili > yuksekBasarili, "Diger gorev de hatti kullanabildi");
        bekle(s_hat.cakisma == 0U, "Kurtarmadan sonra da aktarimlar ust uste binmedi");
    }

    static void birakmayanSahibiDene()
    {
        s_yuksek.calissin = false;
        vTaskDelay(pdMS_TO_TICKS(BIRAKMA_MS));
        s_hat.takili = true;
        vTaskDelay(pdMS_TO_TICKS(BIRAKMA_MS));

        uint8_t veri = 0U;
        const TickType_t baslangic = xTaskGetTickCount();
        const Sonuc sonuc = s_i2c.oku(ADRES, 0U, &veri, 1U);
        const TickType_t gecen = xTaskGetTickCount() - baslangic;
        bekle(sonuc == Sonuc::ZAMAN_ASIMI, "Hat bosalmayinca zaman asimi dondu");
        bekle((gecen >= pdMS_TO_TICKS(PaylasilanI2c::EN_COK_BEKLEME_MS)) &&
                  (gecen < pdMS_TO_TICKS(2U * PaylasilanI2c::EN_COK_BEKLEME_MS)),
              "Bekleme siniri asilmadi");
    }
};

HakemTask s_hakem;

} // namespace

int main()
{
    bekle(s_yuksek.baslat() == Sonuc::BASARILI, "Yuksek basladi");
    bekle(s_dusuk.baslat() == Sonuc::BASARILI, "Dusuk basladi");
    bekle(s_hakem.baslat() == Sonuc::BASARILI, "Hakem basladi");

    vTaskStartScheduler();
    return EXIT_FAILURE; // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}
