/**
 * @file    guc_task.hpp
 * @brief   Güç modu kararını veren görev. Üç kopyası çalışır (görev TMR).
 *
 * @details Üç kopya aynı kodu kendi yığınında çalıştırır ve aynı girdiden ayrı ayrı karar çıkarır. Bir kopya
 *          bozulur veya kilitlenirse diğer ikisi çoğunluğu oluşturur.
 *
 *          Sınırlama: Üçü de aynı işlemcide ve aynı program kodunu çalıştırır. Koruma, bir görevin verisinin,
 *          yığınının veya akışının bozulmasına karşıdır; ortak kod hatasına veya işlemci arızasına karşı
 * değildir (K-009).
 *
 * @gereksinim G-02, G-04
 * @bagimlilik alt_sistemler/guc/karar_kanali.hpp, enjeksiyon/hata_noktasi.hpp, rtos/task.hpp
 */
#pragma once

#include "alt_sistemler/guc/karar_kanali.hpp"
#include "enjeksiyon/hata_noktasi.hpp"
#include "rtos/task.hpp"

#include <cstddef>
#include <cstdint>

namespace kupuydu::alt_sistemler
{

class GucTask final : public rtos::Task
{
  public:
    // Oylayıcı durursa kopya bu aralıkla yine de kalp atışı verir; suçsuz yere yeniden başlatılmaz.
    static constexpr uint32_t GIRDI_BEKLEME_MS = 1000U;

    // kopya: 0, 1 veya 2; her görevde farklı olmalıdır.
    template <std::size_t KELIME>
    GucTask(const char* ad, uint32_t kopya, UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin,
            KararKanali& kanal, enjeksiyon::HataNoktasi& hataNoktasi) noexcept
        : Task(ad, oncelik, yigin), m_kopya(kopya), m_kanal(kanal), m_hataNoktasi(hataNoktasi)
    {
    }

  private:
    void calis() noexcept override;

    const uint32_t m_kopya;
    KararKanali& m_kanal;
    enjeksiyon::HataNoktasi& m_hataNoktasi;
};

} // namespace kupuydu::alt_sistemler
