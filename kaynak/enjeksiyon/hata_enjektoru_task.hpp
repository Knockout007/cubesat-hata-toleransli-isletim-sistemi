/**
 * @file    hata_enjektoru_task.hpp
 * @brief   Bilgisayardan gelen komutla hata üreten görev. Uçuş derlemesinde yoktur.
 *
 * @details Deneylerde (D4, D5, D9) hatalar kart üzerinde ve istenen anda oluşsun diye vardır.
 *          Görev watchdog ile izlenmez: susması deneyi durdurur, uyduyu etkilemez.
 *
 *          Bellek hataları her tür ve bölge için ayrı bir dizidir, hepsi aynı anda sürebilir. Her hata log'a
 *          yazılır; satırdaki sıra numarası atlıyorsa log satırı kaybolmuştur.
 *
 * @gereksinim G-07, G-09
 * @bagimlilik driver/i_bayt_alici.hpp,
 *          enjeksiyon/{hata_noktasi,enjeksiyon_komutu,bit_hatasi_ureteci,hata_hedefi,latch_up_taklidi}.hpp
 */
#pragma once

#include "driver/i_bayt_alici.hpp"
#include "enjeksiyon/bit_hatasi_ureteci.hpp"
#include "enjeksiyon/enjeksiyon_komutu.hpp"
#include "enjeksiyon/hata_hedefi.hpp"
#include "enjeksiyon/hata_noktasi.hpp"
#include "enjeksiyon/latch_up_taklidi.hpp"
#include "hata_tolerans/reset_kaydi.hpp"
#include "rtos/log_task.hpp"
#include "rtos/task.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace kupuydu::enjeksiyon
{

class HataEnjektoruTask final : public rtos::Task
{
  public:
    static constexpr std::size_t GUC_KOPYA_SAYISI = 3U;

    using HardFaultUretici = void (*)() noexcept;

    // Enjektörün etkilediği parçalar.
    struct Hedefler
    {
        HataNoktasi& gorev;
        const rtos::Task& denetleyici;
        hata_tolerans::ResetKaydi& resetKaydi;
        std::array<HataNoktasi*, GUC_KOPYA_SAYISI> gucKopyalari;
        std::array<IHataHedefi*, HATA_BOLGESI_SAYISI> bellekler; // HataBolgesi sırasıyla.
        LatchUpTaklidi& latchUp;
        HardFaultUretici hardFaultUret; // İşlemciye özgü olduğu için platform verir.
    };

    template <std::size_t KELIME>
    HataEnjektoruTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, driver::IBaytAlici& alici,
                      rtos::LogTask& log, const Hedefler& hedefler) noexcept
        : Task("HataEnjektoru", oncelik, yigin), m_alici(alici), m_log(log), m_hedefler(hedefler)
    {
    }

  private:
    void calis() noexcept override;
    void uygula(const KomutIstegi& istek) noexcept;
    void bitHatasiniAyarla(const BitHatasiIstegi& istek) noexcept;
    void bitHatalariniUret(uint32_t gecenMs) noexcept;
    void bitCevir(uint32_t tur, uint32_t bolge, uint32_t sira) noexcept;
    [[nodiscard]] bool bitHatasiSuruyorMu() const noexcept;
    void denetleyiciyiDurdur() noexcept;
    void bildirVeBekle(const char* olay) noexcept;

    driver::IBaytAlici& m_alici;
    rtos::LogTask& m_log;
    const Hedefler m_hedefler;
    std::array<std::array<BitHatasiUreteci, HATA_BOLGESI_SAYISI>, HATA_TURU_SAYISI> m_ureticiler;
};

} // namespace kupuydu::enjeksiyon
