/**
 * @file    task.hpp
 * @brief   FreeRTOS görevini saran temel sınıf.
 *
 * @details Türeyen sınıf yalnızca calis() metodunu yazar (C#'ta Thread'i saran bir sınıf gibi).
 *          Bellek statiktir: yığın dışarıdan verilir, böylece her görevin yığın boyu görevlerin kurulduğu tek
 *          yerde görünür.
 *
 *          Dikkat: Görev yeniden başlatılınca calis() baştan çağrılır ama nesne aynı kalır, üye değişkenler
 * eski değerlerini korur. Görevin durumu bozulmuş olabilir; calis() her şeyi kendisi ilk haline getirmelidir.
 *
 * @gereksinim G-01, G-07
 * @bagimlilik rtos/i_kalp_atisi.hpp, ortak/sonuc.hpp, FreeRTOS
 */
#pragma once

#include "ortak/sonuc.hpp"
#include "rtos/i_kalp_atisi.hpp"

#include <FreeRTOS.h>
#include <task.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace kupuydu::rtos
{

template <std::size_t KELIME> using TaskYigini = std::array<StackType_t, KELIME>;

class Task
{
  public:
    Task(const Task&) = delete;
    Task& operator=(const Task&) = delete;

    // Görevi FreeRTOS'a tanıtır. Zamanlayıcı başlamadan da çağrılabilir.
    // Dönüş: BASARILI, zaten başlatılmışsa GECERSIZ_PARAMETRE, kurulamazsa DONANIM_HATASI.
    [[nodiscard]] Sonuc baslat() noexcept;

    // Görevi siler ve temiz yığınla baştan başlatır. Görev kendisi için çağıramaz.
    // Görev o an bir mutex tutuyorsa mutex kilitli kalır; paylaşılan veri için KritikBolge kullanılır
    // (K-018).
    [[nodiscard]] Sonuc yenidenBaslat() noexcept;

    // Kalp atışlarının nereye ve hangi numarayla gideceğini belirler. baslat()'tan önce çağrılır.
    void denetimeBagla(IKalpAtisiAlici& alici, uint32_t taskNo) noexcept;

    [[nodiscard]] const char* ad() const noexcept { return m_ad; }

    // FreeRTOS saatinin milisaniye karşılığı. Yaklaşık 50 günde bir başa döner.
    [[nodiscard]] static uint32_t simdiMs() noexcept;

  protected:
    // ad: FreeRTOS ilk 15 harfini saklar.
    template <std::size_t KELIME>
    Task(const char* ad, UBaseType_t oncelik, TaskYigini<KELIME>& yigin) noexcept
        : m_ad(ad), m_oncelik(oncelik), m_yigin(yigin.data()), m_yiginKelime(static_cast<uint32_t>(KELIME))
    {
    }
    ~Task() = default; // Nesneler statiktir, temel sınıf üzerinden silinmez.

    // Görevin sonsuz döngüsü. Geri dönerse görev susmuş sayılır ve denetleyici onu yeniden başlatır.
    virtual void calis() noexcept = 0;

    // "Yaşıyorum" der. Döngünün her turunda, işin kendisi bittikten sonra çağrılır.
    void kalpAtisi() noexcept;

    // sonUyanma'dan bir periyot sonrasına kadar bekler. İşin süresi periyodu kaydırmaz.
    static void periyotBekle(TickType_t& sonUyanma, uint32_t periyotMs) noexcept;

  private:
    static void giris(void* nesne) noexcept;

    const char* const m_ad;
    const UBaseType_t m_oncelik;
    StackType_t* const m_yigin;
    const uint32_t m_yiginKelime;
    IKalpAtisiAlici* m_alici = nullptr;
    uint32_t m_taskNo = 0U;
    TaskHandle_t m_task = nullptr;
    StaticTask_t m_kayit{};
};

} // namespace kupuydu::rtos
