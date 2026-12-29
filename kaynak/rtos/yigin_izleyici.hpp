/**
 * @file    yigin_izleyici.hpp
 * @brief   Görevlerin kalan yığınını sırayla, her çağrıda bir görev olarak bildirir.
 *
 * @details Kalan yığını bulmak için FreeRTOS hiç dokunulmamış baytları tek tek sayar. Bütün görevler bir anda
 *          ölçülseydi çağıran görev gereksiz yere uzun süre meşgul kalırdı.
 *
 * @gereksinim G-05, G-07
 * @bagimlilik rtos/task.hpp, rtos/yigin_durumu.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"
#include "rtos/task.hpp"
#include "rtos/yigin_durumu.hpp"

#include <array>
#include <cstdint>

namespace kupuydu::rtos
{

class YiginIzleyici
{
  public:
    static constexpr uint32_t MAKS_TASK = 16U;

    YiginIzleyici() = default;
    YiginIzleyici(const YiginIzleyici&) = delete;
    YiginIzleyici& operator=(const YiginIzleyici&) = delete;

    // Görevi listeye alır. Görevler çalışmaya başlamadan önce çağrılır.
    // Dönüş: BASARILI veya DOLU.
    [[nodiscard]] Sonuc ekle(const Task& task) noexcept;

    // Sıradaki görevin yığınını ölçer; liste bitince başa döner. Tek bir görevden çağrılır.
    // Dönüş: BASARILI veya liste boşsa GECERSIZ_PARAMETRE (cikti değişmez).
    [[nodiscard]] Sonuc siradaki(YiginDurumu& cikti) noexcept;

  private:
    std::array<const Task*, MAKS_TASK> m_tasklar{};
    uint32_t m_taskSayisi = 0U;
    uint32_t m_sira = 0U;
};

} // namespace kupuydu::rtos
