/**
 * @file    yuk_anahtarlari.hpp
 * @brief   Üç yükü (LED) güç moduna göre açıp kapatan sınıf.
 *
 * @details Yükler 3,3 V'tan beslenir ve pin toprağa çeker (K-027): pin 0 iken yük açıktır.
 *
 * @gereksinim G-04
 * @bagimlilik alt_sistemler/guc/guc_modu.hpp, alt_sistemler/guc/asiri_akim_korumasi.hpp, driver/i_gpio.hpp
 */
#pragma once

#include "alt_sistemler/guc/asiri_akim_korumasi.hpp"
#include "alt_sistemler/guc/guc_modu.hpp"
#include "driver/i_gpio.hpp"

namespace kupuydu::alt_sistemler
{

class YukAnahtarlari
{
  public:
    YukAnahtarlari(driver::IGpio& radyo, driver::IGpio& isitici, driver::IGpio& faydaliYuk) noexcept
        : m_radyo(radyo), m_isitici(isitici), m_faydaliYuk(faydaliYuk)
    {
    }

    YukAnahtarlari(const YukAnahtarlari&) = delete;
    YukAnahtarlari& operator=(const YukAnahtarlari&) = delete;

    // GUVENLI modda ve geçersiz bir modda faydalı yük çalışamaz.
    [[nodiscard]] static bool faydaliYukeIzinVarMi(GucModu mod) noexcept
    {
        return (mod == GucModu::NORMAL) || (mod == GucModu::DUSUK_GUC);
    }

    // faydaliYukIstendi: komutla kapatıldıysa false; mod izin verse de yük kapalı kalır.
    // koruma: aşırı akım çeken yük, mod ne olursa olsun kapalı tutulur.
    // Mod değişmese de her turda çağrılır: pin register'ında bir bit bozulduysa böylece düzelir.
    void uygula(GucModu mod, bool faydaliYukIstendi, const AsiriAkimKorumasi& koruma) noexcept
    {
        // Radyoyu mod hiç kapatmaz; kapatsaydı uyduya bir daha komut gönderilemezdi. Koruma ise kendisi geri
        // açar.
        anahtarla(m_radyo, !koruma.kesikMi(YukKanali::RADYO));
        anahtarla(m_isitici, (mod == GucModu::NORMAL) && !koruma.kesikMi(YukKanali::ISITICI));
        anahtarla(m_faydaliYuk,
                  faydaliYukIstendi && faydaliYukeIzinVarMi(mod) && !koruma.kesikMi(YukKanali::FAYDALI_YUK));
    }

  private:
    static void anahtarla(driver::IGpio& pin, bool acik) noexcept { pin.yaz(!acik); }

    driver::IGpio& m_radyo;
    driver::IGpio& m_isitici;
    driver::IGpio& m_faydaliYuk;
};

} // namespace kupuydu::alt_sistemler
