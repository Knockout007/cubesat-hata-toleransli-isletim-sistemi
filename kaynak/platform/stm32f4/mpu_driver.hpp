/**
 * @file    mpu_driver.hpp
 * @brief   Bellek koruma birimini (MPU) kurar: program ve kritik veriler salt okunur olur.
 *
 * @details Yasak yazma belleğe ulaşmaz, işlemci MemManage hatasına düşer. Hatanın önceliği bilerek en
 * düşüktür: kritik bölgede veya bir kesmede oluşan ihlal bu öncelikle işlenemez, HardFault'a yükselir ve kart
 *          resetlenir. İşleyiciye bu yüzden yalnızca tek başına başlatılabilecek bir görev düşer (K-052).
 *
 * @gereksinim G-02, G-07
 * @bagimlilik driver/i_yazma_korumasi.hpp, ortak/sonuc.hpp, CMSIS
 */
#pragma once

#include "driver/i_yazma_korumasi.hpp"
#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::stm32f4
{

struct BellekErisimHatasi
{
    uint32_t adres; // Erişilmek istenen yer. Komut okuma ihlalinde komut ile aynıdır.
    uint32_t komut; // Erişen komutun adresi; hangi satır olduğu .elf dosyasından bulunur.
    bool gorevKurtarilabilir;
};

class MpuDriver final : public driver::IYazmaKorumasi
{
  public:
    // veriBoyu: kritik verilerin bölgesi, mpuBoyu() ile bulunan boy.
    constexpr explicit MpuDriver(uint32_t veriBoyu) noexcept : m_veriBoyu(veriBoyu) {}

    MpuDriver(const MpuDriver&) = delete;
    MpuDriver& operator=(const MpuDriver&) = delete;

    // Bölgeleri kurar ve korumayı açar. Görevler başlamadan bir kez çağrılır.
    // Dönüş: BASARILI, veri bölgesi hizalı değilse GECERSIZ_PARAMETRE, ayar MPU'ya yazılamadıysa
    // DONANIM_HATASI.
    [[nodiscard]] Sonuc baslat(const void* veri) const noexcept;

    void ac() const noexcept override;
    void kapat() const noexcept override;

    // MemManage işleyicisinden bir kez çağrılır: hatayı okur ve kaydını siler.
    [[nodiscard]] static BellekErisimHatasi hatayiAl() noexcept;

  private:
    void veriBolgesiniYaz(bool korunur) const noexcept;

    uint32_t m_veriBoyu;
};

} // namespace kupuydu::stm32f4
