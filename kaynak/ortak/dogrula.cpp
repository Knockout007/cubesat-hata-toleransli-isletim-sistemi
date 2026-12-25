/**
 * @file    dogrula.cpp
 * @brief   DogrulamaKaydi sınıfının gerçeklemesi.
 *
 * @bagimlilik ortak/dogrula.hpp
 */
#include "ortak/dogrula.hpp"

#include <cstdlib>

namespace kupuydu
{

std::atomic<uint32_t> DogrulamaKaydi::s_hataSayisi{0U};
std::atomic<DogrulamaKaydi::Bildirici> DogrulamaKaydi::s_bildirici{nullptr};

void DogrulamaKaydi::bildiriciAyarla(Bildirici bildirici) noexcept
{
    s_bildirici.store(bildirici);
}

void DogrulamaKaydi::bildir(const char* kosul, const char* dosya, uint32_t satir) noexcept
{
    // Önce say: bildirici takılsa bile hata kayda geçmiş olur.
    s_hataSayisi.fetch_add(1U);

    const Bildirici bildirici = s_bildirici.load();
    if (bildirici != nullptr)
    {
        bildirici(kosul, dosya, satir);
    }
}

uint32_t DogrulamaKaydi::hataSayisi() noexcept
{
    return s_hataSayisi.load();
}

void DogrulamaKaydi::sifirla() noexcept
{
    s_hataSayisi.store(0U);
}

void DogrulamaKaydi::durdur() noexcept
{
    std::abort();
}

} // namespace kupuydu
