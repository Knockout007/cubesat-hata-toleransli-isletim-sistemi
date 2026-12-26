/**
 * @file    haberlesme_task.hpp
 * @brief   Yer istasyonuyla konuşan görev: komut alır, telemetri gönderir.
 *
 * @details Saniyede bir durum paketi ve telemetri kuyruğunda biriken ölçümler gider. Çözülebilen her komuta
 *          sonucunu bildiren bir CEVAP paketi döner. Bozuk çerçeveye cevap verilmez, yalnızca sayılır: kimden
 *          ve ne için geldiği bilinemez.
 *
 *          Paket dışında gelen düz metin hata enjektörüne aktarılır (K-024). Uçuş derlemesinde enjektör
 *          yoktur; metin atılır, enjeksiyon komutu reddedilir.
 *
 * @gereksinim G-05, G-06
 * @bagimlilik alt_sistemler/haberlesme, alt_sistemler/guc/guc_yonetimi.hpp, telemetri/telemetri_kuyrugu.hpp,
 *             rtos/bayt_kanali.hpp, rtos/task.hpp
 */
#pragma once

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "alt_sistemler/haberlesme/cerceve_ayirici.hpp"
#include "driver/i_bayt_alici.hpp"
#include "driver/i_uart.hpp"
#include "rtos/bayt_kanali.hpp"
#include "rtos/task.hpp"
#include "telemetri/paket.hpp"
#include "telemetri/telemetri_kuyrugu.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace kupuydu::alt_sistemler
{

class HaberlesmeTask final : public rtos::Task
{
  public:
    static constexpr uint32_t PERIYOT_MS = 1000U;
    // Çerçevenin baytları arka arkaya gelir (115200 baud'da 87 us); bu kadar susan hat çerçeveyi yarım
    // bıraktı.
    static constexpr uint32_t CERCEVE_BOSLUGU_MS = 50U;

    struct Baglantilar
    {
        driver::IBaytAlici& alici;
        driver::IUart& uart;
        GucYonetimi& guc;
        telemetri::TelemetriKuyrugu& kuyruk;
        rtos::BaytKanali* enjektor; // Enjektör yoksa nullptr.
    };

    template <std::size_t KELIME>
    HaberlesmeTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, const Baglantilar& baglanti) noexcept
        : Task("Haberlesme", oncelik, yigin), m_baglanti(baglanti)
    {
    }

    [[nodiscard]] uint32_t bozukCerceveSayisi() const noexcept { return m_bozukCerceve; }

  private:
    void calis() noexcept override;
    void baytBekle(CerceveAyirici& ayirici, uint32_t kalanMs) noexcept;
    void baytIsle(CerceveAyirici& ayirici, uint8_t bayt) noexcept;
    void komutuIsle(const telemetri::Paket& komut) noexcept;
    [[nodiscard]] Sonuc uygula(const telemetri::Paket& komut) noexcept;
    [[nodiscard]] Sonuc enjektoreVer(const telemetri::Yuk& metin) noexcept;
    void durumGonder() noexcept;
    void olcumleriGonder() noexcept;
    void gonder(telemetri::PaketTuru tur, const telemetri::Yuk& yuk) noexcept;

    const Baglantilar m_baglanti;
    std::atomic<uint32_t> m_bozukCerceve{0U};
    uint16_t m_sira = 0U; // Görev yeniden başlasa da sürer; yer istasyonu bunu kayıp paket sanmasın.
};

} // namespace kupuydu::alt_sistemler
