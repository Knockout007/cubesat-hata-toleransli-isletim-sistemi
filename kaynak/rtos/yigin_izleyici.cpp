/**
 * @file    yigin_izleyici.cpp
 * @brief   YiginIzleyici sınıfının gerçeklemesi.
 *
 * @bagimlilik rtos/yigin_izleyici.hpp
 */
#include "rtos/yigin_izleyici.hpp"

namespace kupuydu::rtos
{

Sonuc YiginIzleyici::ekle(const Task& task) noexcept
{
    if (m_taskSayisi >= MAKS_TASK)
    {
        return Sonuc::DOLU;
    }
    m_tasklar[m_taskSayisi] = &task;
    ++m_taskSayisi;
    return Sonuc::BASARILI;
}

Sonuc YiginIzleyici::siradaki(YiginDurumu& cikti) noexcept
{
    // Sıra veya sayı RAM'de bozulursa dizinin dışı okunmasın.
    if ((m_sira >= m_taskSayisi) || (m_sira >= MAKS_TASK))
    {
        m_sira = 0U;
    }
    const Task* const task = m_tasklar[m_sira];
    if (task == nullptr)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    ++m_sira;
    cikti = task->yiginDurumu();
    return Sonuc::BASARILI;
}

} // namespace kupuydu::rtos
