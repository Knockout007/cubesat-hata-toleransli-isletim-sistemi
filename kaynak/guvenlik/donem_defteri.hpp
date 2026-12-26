/**
 * @file    donem_defteri.hpp
 * @brief   Her açılışa daha önce hiç kullanılmamış, hep artan bir dönem numarası verir.
 *
 * @details Her dönem için kalıcı bellekte bir kelime işaretlenir; numara, işaretli son kelimenin sırasıdır.
 *          Sayı yazılmadığı için bozulacak bir sayı da yoktur. Güç kesintisinden sonra da sürer.
 *
 *          Bir kelime, bitlerinin çoğu 0 ise işaretli sayılır. Tek bir bit hatası bu yüzden ne boş bir
 *          kelimeyi işaretli gösterip numaraları tüketebilir ne de kullanılmış bir numarayı geri getirebilir.
 *
 *          Sınırlama: Bellek dolunca yeni dönem verilmez (K-036).
 *
 * @gereksinim G-02, G-08
 * @bagimlilik driver/i_isaret_bellegi.hpp, ortak/bit_islemleri.hpp
 */
#pragma once

#include "driver/i_isaret_bellegi.hpp"
#include "ortak/sonuc.hpp"

#include <cstdint>

namespace kupuydu::guvenlik
{

class DonemDefteri
{
  public:
    explicit DonemDefteri(driver::IIsaretBellegi& bellek) noexcept : m_bellek(bellek) {}

    DonemDefteri(const DonemDefteri&) = delete;
    DonemDefteri& operator=(const DonemDefteri&) = delete;

    // Yeni bir dönem açar ve numarasını (1'den başlar) donem'e yazar.
    // Dönüş: BASARILI, bellek bittiyse DOLU, işaret yazılamadıysa DONANIM_HATASI. Hatada donem değişmez.
    [[nodiscard]] Sonuc yeniDonem(uint32_t& donem) noexcept;

  private:
    [[nodiscard]] bool isaretliMi(uint32_t sira) const noexcept;

    driver::IIsaretBellegi& m_bellek;
};

} // namespace kupuydu::guvenlik
