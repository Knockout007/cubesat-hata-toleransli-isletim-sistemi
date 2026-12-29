/**
 * @file    guc_oylayici_task.hpp
 * @brief   Gücü ölçen, üç kopyanın kararını oylayan ve sonucu uygulayan görev.
 *
 * @details Her tur: ölç, girdiyi dağıt, oyları topla, çoğunluğu uygula. Çoğunluk yoksa GUVENLI mod seçilir.
 *
 *          Sınırlama: Oylayıcının kendisi tektir. Ölçümü veya oylamayı bozan bir hata maskelenmez; görev
 *          kilitlenirse watchdog'a kalır.
 *
 * @gereksinim G-02, G-04
 * @bagimlilik alt_sistemler/guc/guc_yonetimi.hpp, alt_sistemler/guc/karar_kanali.hpp, rtos/log_task.hpp
 */
#pragma once

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "alt_sistemler/guc/karar_kanali.hpp"
#include "hata_tolerans/oylayici.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace kupuydu::alt_sistemler
{

class GucOylayiciTask final : public rtos::Task
{
  public:
    static constexpr uint32_t PERIYOT_MS = 500U;
    static constexpr uint32_t OY_BEKLEME_MS =
        100U; // Karar mikrosaniyeler sürer; bu süre kilitlenen kopya içindir.
    static constexpr uint32_t SUPHE_SINIRI =
        3U; // Üst üste bu kadar yanlış oy veren kopya yeniden başlatılır.

    template <std::size_t KELIME>
    GucOylayiciTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, GucYonetimi& guc,
                    KararKanali& kanal, rtos::LogTask& log) noexcept
        : Task("GucOylayici", oncelik, yigin), m_guc(guc), m_kanal(kanal), m_log(log)
    {
    }

    // Üç kopyanın aynı oyu vermediği tur sayısı (D4).
    [[nodiscard]] uint32_t uyusmazlikSayisi() const noexcept { return m_uyusmazlikSayisi; }

  private:
    using Oylayici = hata_tolerans::Oylayici<GucModu>;
    static constexpr char OY_YOK = '-';
    using OyHarfleri = std::array<char, KararKanali::KOPYA_SAYISI>;

    void calis() noexcept override;
    // Bu turun oylarını toplar; eski turlardan kalanları atar.
    void oylariTopla(Oylayici& oylayici, OyHarfleri& harfler) noexcept;
    void suphelileriBul(const Oylayici& oylayici, const OyHarfleri& harfler) noexcept;
    void turuYaz(Sonuc sonuc, GucModu karar, const OyHarfleri& harfler) noexcept;

    void yukOlaylariniYaz() noexcept;

    GucYonetimi& m_guc;
    KararKanali& m_kanal;
    rtos::LogTask& m_log;
    std::atomic<uint32_t> m_uyusmazlikSayisi{0U};
    std::array<uint32_t, KararKanali::KOPYA_SAYISI> m_yanlisOylar{};
    YukKorumaDurumlari m_yazilanYukler{}; // Log'a yazılan son hal.
    uint32_t m_tur = 0U; // Görev yeniden başlasa da artmayı sürdürür; eski oylar yeni tura sayılmaz.
};

} // namespace kupuydu::alt_sistemler
