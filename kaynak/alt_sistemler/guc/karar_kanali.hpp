/**
 * @file    karar_kanali.hpp
 * @brief   Oylayıcı görev ile üç güç görevi arasındaki kuyruklar.
 *
 * @details Oylayıcı her turda aynı girdiyi üç kopyaya dağıtır, kopyalar oylarını geri gönderir. Girdi her
 *          kopyanın kendi kuyruğuna ayrı ayrı yazılır; bir kopyanınki bozulursa diğerleri etkilenmez. Oy, tur numarası
 *          taşır: geç kalan bir oy yanlış tura sayılmaz.
 *
 * @gereksinim G-01, G-02
 * @bagimlilik alt_sistemler/guc/guc_modu.hpp, hata_tolerans/oylayici.hpp, FreeRTOS
 */
#pragma once

#include "alt_sistemler/guc/guc_modu.hpp"
#include "hata_tolerans/koruma.hpp"
#include "hata_tolerans/oylayici.hpp"

#include <FreeRTOS.h>
#include <queue.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace kupuydu::alt_sistemler
{

struct KararTuru
{
    uint32_t tur = 0U;
    KararGirdisi girdi;
};

struct KararOyu
{
    uint32_t tur = 0U;
    uint32_t kopya = 0U; // 0, 1 veya 2
    GucModu karar = GucModu::GUVENLI;
};

class KararKanali
{
  public:
    static constexpr uint32_t KOPYA_SAYISI = hata_tolerans::Oylayici<GucModu>::KOPYA_SAYISI;
    // Çalıştırılan ve oyu beklenen kopyalar. TMR kapalı derlemede kararı tek görev verir.
    static constexpr uint32_t CALISAN_KOPYA = hata_tolerans::koruma::TMR ? KOPYA_SAYISI : 1U;

    KararKanali() = default;
    KararKanali(const KararKanali&) = delete;
    KararKanali& operator=(const KararKanali&) = delete;

    // Kuyrukları kurar. Görevler başlamadan önce bir kez çağrılır.
    void kur() noexcept;

    // Oylayıcı görev: turu başlatır. Kopya öncekini hâlâ almadıysa eskisinin yerine yenisi konur.
    void dagit(const KararTuru& tur) noexcept;

    // Oylayıcı görev: sıradaki oyu alır. Dönüş: beklemeMs içinde oy gelmezse false.
    [[nodiscard]] bool oyAl(KararOyu& cikti, uint32_t beklemeMs) noexcept;

    // Kopya: kendi girdisini bekler. kopya, KOPYA_SAYISI'ndan küçük olmalıdır.
    [[nodiscard]] bool girdiAl(uint32_t kopya, KararTuru& cikti, uint32_t beklemeMs) noexcept;

    // Kopya: oyunu bırakır, beklemez. Kuyruk doluysa oy atılır ve kopya o turda sessiz sayılır.
    void oyVer(const KararOyu& oy) noexcept;

    // Üst üste yanlış oy veren kopyayı işaretler. İşaretli kopya kalp atışını keser ve denetleyici onu
    // yeniden başlatır. Yeniden başlatmanın tek yetkilisi böylece denetleyici olarak kalır.
    void supheliYap(uint32_t kopya) noexcept { m_supheli[kopya] = true; }
    void supheyiKaldir(uint32_t kopya) noexcept { m_supheli[kopya] = false; }
    [[nodiscard]] bool supheliMi(uint32_t kopya) const noexcept { return m_supheli[kopya]; }

  private:
    static constexpr uint32_t OY_KUYRUGU_BOYU = 2U * KOPYA_SAYISI; // Geç kalan bir turun oyları da sığsın.

    struct GirdiKuyrugu
    {
        QueueHandle_t kuyruk = nullptr;
        StaticQueue_t kayit{};
        std::array<uint8_t, sizeof(KararTuru)> bellek{};
    };

    std::array<GirdiKuyrugu, KOPYA_SAYISI> m_girdiler{};
    QueueHandle_t m_oylar = nullptr;
    StaticQueue_t m_oyKaydi{};
    std::array<uint8_t, OY_KUYRUGU_BOYU * sizeof(KararOyu)> m_oyBellegi{};
    std::array<std::atomic<bool>, KOPYA_SAYISI> m_supheli{};
};

} // namespace kupuydu::alt_sistemler
