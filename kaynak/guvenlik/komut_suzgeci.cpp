/**
 * @file    komut_suzgeci.cpp
 * @brief   KomutSuzgeci sınıfının gerçeklemesi.
 *
 * @bagimlilik guvenlik/komut_suzgeci.hpp
 */
#include "guvenlik/komut_suzgeci.hpp"

namespace kupuydu::guvenlik
{

bool KomutSuzgeci::kabulEt(telemetri::Paket& komut) noexcept
{
    uint64_t son = 0U;
    if (!kullanilabilirMi(m_sonKabul.oku(son)))
    {
        // Hangi komutların kullanıldığı artık bilinmiyor. Yeni dönem açılır ve hepsi birden geçersiz kalır;
        // açılamazsa kayıt onarılmaz ve komut reddedilmeye devam eder.
        uint32_t donem = 0U;
        if (m_sayac.yeniDonem(donem) == Sonuc::BASARILI)
        {
            m_sonKabul.yaz(0U);
        }
        return false;
    }
    if ((komut.sayac <= son) || !donemiDogruMu(komut.yuk))
    {
        return false;
    }
    // Komut uygulanmadan önce kaydedilir: görev arada yeniden başlatılırsa komut iki kez uygulanmasın.
    m_sonKabul.yaz(komut.sayac);
    telemetri::Yuk asil;
    for (uint32_t i = DONEM_BOYU; i < komut.yuk.boyut(); ++i)
    {
        static_cast<void>(asil.ekle(komut.yuk.veri()[i]));
    }
    komut.yuk = asil;
    return true;
}

bool KomutSuzgeci::donemiDogruMu(const telemetri::Yuk& yuk) noexcept
{
    constexpr uint32_t BAYT_BIT = 8U;
    uint32_t simdiki = 0U;
    if ((yuk.boyut() < DONEM_BOYU) || !kullanilabilirMi(m_sayac.donem(simdiki)))
    {
        return false;
    }
    uint32_t gelen = 0U;
    for (uint32_t i = 0U; i < DONEM_BOYU; ++i)
    {
        gelen |= static_cast<uint32_t>(yuk.veri()[i]) << (i * BAYT_BIT);
    }
    return gelen == simdiki;
}

} // namespace kupuydu::guvenlik
