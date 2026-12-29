/**
 * @file    mpu_driver.cpp
 * @brief   MpuDriver sınıfının gerçeklemesi.
 *
 * @bagimlilik platform/stm32f4/mpu_driver.hpp, platform/stm32f4/mpu_bolgesi.hpp
 */
#include "platform/stm32f4/mpu_driver.hpp"

#include "platform/stm32f4/mpu_bolgesi.hpp"

#include "main.h"

#include <FreeRTOS.h>

#include <array>

extern "C" const volatile uint32_t _defter_basi[]; // Linker betiği tanımlar.

namespace kupuydu::stm32f4
{

namespace
{

constexpr uint32_t PROGRAM_BOYU = 512U * 1024U; // Flash'ın tamamı; 384 KB bir MPU boyu değildir.
constexpr uint32_t DEFTER_YERI = 384U * 1024U;
constexpr uint8_t DEFTER_PARCALARI =
    0xC0U; // Son iki 64 KB: paket sayacının dönemleri buraya yazılır (K-036).

// Flash, açılışta 0 adresinden de görünür. Orası da kapatılınca nullptr'a yazma yakalanır.
constexpr MpuBolgesi PROGRAM = saltOkunurBolge(FLASH_BASE, PROGRAM_BOYU, MpuIcerigi::KOD, DEFTER_PARCALARI);
constexpr MpuBolgesi SIFIR_ADRESI = saltOkunurBolge(0U, PROGRAM_BOYU, MpuIcerigi::KOD);
constexpr uint32_t VERI_BOLGESI = 2U;
constexpr uint32_t BOLGE_SAYISI = 3U;

// Hesap, üreticinin makrolarıyla aynı değeri vermelidir.
static_assert(PROGRAM.ayar ==
              ARM_MPU_RASR(0U, ARM_MPU_AP_RO, 0U, 0U, 1U, 0U, DEFTER_PARCALARI, ARM_MPU_REGION_SIZE_512KB));
static_assert(saltOkunurBolge(SRAM1_BASE, 128U, MpuIcerigi::VERI).ayar ==
              ARM_MPU_RASR(1U, ARM_MPU_AP_RO, 0U, 0U, 1U, 0U, 0U, ARM_MPU_REGION_SIZE_128B));
static_assert(mpuBolgesiGecerliMi(FLASH_BASE, PROGRAM_BOYU));

} // namespace

Sonuc MpuDriver::baslat(const void* veri) const noexcept
{
    const auto veriAdresi = reinterpret_cast<uint32_t>(veri);
    if (!mpuBolgesiGecerliMi(veriAdresi, m_veriBoyu) ||
        (reinterpret_cast<uint32_t>(_defter_basi) != (FLASH_BASE + DEFTER_YERI)))
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    const std::array<MpuBolgesi, BOLGE_SAYISI> bolgeler{
        PROGRAM, SIFIR_ADRESI, saltOkunurBolge(veriAdresi, m_veriBoyu, MpuIcerigi::VERI)};

    ARM_MPU_Disable();
    bool yazildi = true;
    for (uint32_t no = 0U; no < BOLGE_SAYISI; ++no)
    {
        MPU->RNR = no;
        MPU->RBAR = bolgeler[no].taban;
        MPU->RASR = bolgeler[no].ayar;
        yazildi = yazildi && ((MPU->RBAR & MPU_RBAR_ADDR_Msk) == bolgeler[no].taban) &&
                  (MPU->RASR == bolgeler[no].ayar);
    }
    if (!yazildi)
    {
        return Sonuc::DONANIM_HATASI;
    }
    NVIC_SetPriority(MemoryManagement_IRQn, configKERNEL_INTERRUPT_PRIORITY >> (8U - configPRIO_BITS));
    // PRIVDEFENA: bölge tanımlanmayan bellek eskisi gibi kullanılır. MemManage'ı da bu çağrı açar.
    ARM_MPU_Enable(MPU_CTRL_PRIVDEFENA_Msk);
    return Sonuc::BASARILI;
}

void MpuDriver::ac() const noexcept
{
    veriBolgesiniYaz(false);
}

void MpuDriver::kapat() const noexcept
{
    veriBolgesiniYaz(true);
}

void MpuDriver::veriBolgesiniYaz(bool korunur) const noexcept
{
    __DMB(); // Önceki yazmalar eski ayarla tamamlansın.
    MPU->RNR = VERI_BOLGESI;
    // Bölge kapanınca altındaki bellek olağan, yani yazılabilir haline döner. Adres register'ı değişmez.
    MPU->RASR = korunur ? saltOkunurBolge(0U, m_veriBoyu, MpuIcerigi::VERI).ayar : 0U;
    __DSB();
    __ISB();
}

BellekErisimHatasi MpuDriver::hatayiAl() noexcept
{
    const uint32_t durum = SCB->CFSR & SCB_CFSR_MEMFAULTSR_Msk;
    const uint32_t veriAdresi = SCB->MMFAR; // Bayraklar silinince geçerliliği biter.
    SCB->CFSR = durum;                      // Bayrak 1 yazılarak silinir.

    // Yığına yazılırken veya yığından okunurken oluşan ihlalde görevin kaydı güvenilir değildir.
    constexpr uint32_t YIGIN_HATALARI = SCB_CFSR_MSTKERR_Msk | SCB_CFSR_MUNSTKERR_Msk | SCB_CFSR_MLSPERR_Msk;
    if ((durum & YIGIN_HATALARI) != 0U)
    {
        return {veriAdresi, 0U, false};
    }
    // İşlemci, hataya düşerken görevin register'larını kendi yığınına (PSP) bu sırayla yazar.
    constexpr uint32_t PC_SIRASI = 6U; // R0-R3, R12, LR, PC, xPSR
    const uint32_t komut = reinterpret_cast<const uint32_t*>(__get_PSP())[PC_SIRASI];
    const bool adresVar = (durum & SCB_CFSR_MMARVALID_Msk) != 0U;
    return {adresVar ? veriAdresi : komut, komut, true};
}

} // namespace kupuydu::stm32f4
