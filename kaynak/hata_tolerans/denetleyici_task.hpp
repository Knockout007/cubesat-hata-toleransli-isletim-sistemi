/**
 * @file    denetleyici_task.hpp
 * @brief   TaskDenetleyici'yi düzenli çalıştıran, en yüksek öncelikli görev.
 *
 * @details Karar mantığı TaskDenetleyici'dedir ve PC'de test edilir. Bu sınıf onu FreeRTOS'a bağlar: saati
 * verir, susan görevi siler ve yeniden kurar, olanı log'a yazar.
 *
 *          Önceliği en yüksek olmalıdır. Sonsuz döngüye giren bir görev kendinden düşük öncelikli herkesi
 * durdurur; denetleyici de onların arasında olsaydı kilidi kimse çözemezdi.
 *
 * @gereksinim G-07
 * @bagimlilik hata_tolerans/task_denetleyici.hpp, hata_tolerans/reset_kaydi.hpp, rtos/task.hpp,
 * rtos/log_task.hpp
 */
#pragma once

#include "driver/i_watchdog.hpp"
#include "hata_tolerans/reset_kaydi.hpp"
#include "hata_tolerans/task_denetleyici.hpp"
#include "ortak/sonuc.hpp"
#include "rtos/i_task_baslatici.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace kupuydu::hata_tolerans
{

// Bellek koruma biriminin (MPU) durdurduğu erişim.
struct BellekIhlali
{
    uint32_t adres; // Erişilmek istenen yer.
    uint32_t komut; // Erişen komutun adresi.
};

class DenetleyiciTask final : public rtos::Task, private rtos::ITaskBaslatici
{
  public:
    static constexpr uint32_t PERIYOT_MS = 100U;

    // kararliSureMs: hiçbir görev susmadan bu kadar süre geçerse sistem kararlı sayılır ve hızlı reset sayacı
    // sıfırlanır.
    template <std::size_t KELIME>
    DenetleyiciTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, driver::IWatchdog& watchdog,
                    rtos::LogTask& log, ResetKaydi& resetKaydi, uint32_t kararliSureMs) noexcept
        : Task("Denetleyici", oncelik, yigin), m_log(log), m_resetKaydi(resetKaydi),
          m_kararliSureMs(kararliSureMs), m_denetleyici(*this, watchdog)
    {
    }

    // Görevi izlemeye alır. Görev ve denetleyici başlamadan önce çağrılır.
    // zamanAsimiMs: yüksek öncelikli görevlere daha kısa süre verilmelidir. Kilitlenen görev düşük öncelikli
    // görevleri de susturur; önce suçlu fark edilirse diğerleri kendiliğinden düzelir (K-022).
    // Dönüş: TaskDenetleyici::kaydet() ile aynı.
    [[nodiscard]] Sonuc izle(Task& task, uint32_t zamanAsimiMs) noexcept;

    // Yığınını taşıran görevi kurtarmaya alır ve denetleyiciyi hemen uyandırır. FreeRTOS'un taşma kancasından
    // çağrılır; denetleyici en öncelikli olduğu için taşan görev bir daha çalışmadan silinir.
    // Dönüş: false ise yalnızca bu görevi başlatmak yetmez, kart resetlenmelidir: görev izlenmiyor, taşma
    // koruma bölgesini aşmış veya yazılım watchdog'u kapalı.
    [[nodiscard]] bool yiginTasti(TaskHandle_t task) noexcept;

    // Korunan belleğe erişmek isteyen görevi kurtarmaya alır ve denetleyiciyi hemen uyandırır. Hatanın
    // işleyicisinden çağrılır; işleyici görev değişimini de istemelidir, yoksa görev aynı komutu yineler.
    // Dönüş: false ise kart resetlenmelidir: görev izlenmiyor veya yazılım watchdog'u kapalı.
    [[nodiscard]] bool bellekIhlaliOldu(TaskHandle_t task, const BellekIhlali& ihlal) noexcept;

  private:
    void calis() noexcept override;
    [[nodiscard]] Sonuc yenidenBaslat(uint32_t taskNo) noexcept override;
    void kararliligiIzle(Sonuc sonuc) noexcept;
    [[nodiscard]] uint32_t kurtarilabilirTask(TaskHandle_t task) const noexcept;
    void nedeniYaz(const KurtarmaOlayi& olay) noexcept;
    void olaylariYaz(const TaskDenetleyici::Olaylar& olaylar) noexcept;

    rtos::LogTask& m_log;
    ResetKaydi& m_resetKaydi;
    const uint32_t m_kararliSureMs;
    TaskDenetleyici m_denetleyici;
    std::array<Task*, TaskDenetleyici::MAKS_TASK> m_tasklar{};
    BellekIhlali m_sonIhlal{}; // Denetleyici hemen uyandığı için ikinci bir ihlal bunu okunmadan ezemez.
    uint32_t m_sonSorunMs = 0U;
    bool m_kararli = false;
};

} // namespace kupuydu::hata_tolerans
