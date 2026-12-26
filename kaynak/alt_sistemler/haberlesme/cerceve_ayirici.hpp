/**
 * @file    cerceve_ayirici.hpp
 * @brief   Bayt akışındaki çerçeveleri ve aralarındaki düz metni ayırır.
 *
 * @details Aynı seri porttan hem paketler hem elle yazılan enjektör komutları gelir. Metinde sıfır bayt
 *          bulunmaz; sıfır her zaman çerçeve sınırıdır.
 *
 *          Bozuk bir çerçeveden sonra gelen sınır, yeni çerçevenin başı da olabilir. Bu yüzden ayırıcı
 *          çerçeve içinde kalmayı sürdürür. Hat susarsa çağıran sifirla() ile onu metne döndürür.
 *
 * @gereksinim G-05
 * @bagimlilik telemetri/paket.hpp
 */
#pragma once

#include "ortak/sabit_buffer.hpp"
#include "telemetri/paket.hpp"

#include <cstdint>

namespace kupuydu::alt_sistemler
{

class CerceveAyirici
{
  public:
    enum class Olay : uint8_t
    {
        YOK = 0, // Çerçeve sürüyor.
        METIN,   // Bayt bir çerçevenin parçası değil.
        PAKET,   // CRC'si doğru bir paket tamamlandı; paket() ile okunur.
        BOZUK,   // Çerçeve bitti ama çözülemedi, atıldı.
    };

    [[nodiscard]] Olay ekle(uint8_t bayt) noexcept;

    // Son sağlam paket, hâlâ şifreli. Bir sonraki PAKET olayına kadar değişmez.
    [[nodiscard]] const telemetri::SifreliPaket& paket() const noexcept { return m_paket; }

    [[nodiscard]] bool cerceveIcindeMi() const noexcept { return m_icinde; }

    // Yarım kalan çerçeveyi bırakır. Dönüş: atılan bayt varsa true.
    [[nodiscard]] bool sifirla() noexcept;

  private:
    [[nodiscard]] Olay cerceveyiBitir() noexcept;

    SabitBuffer<uint8_t, telemetri::EN_UZUN_KODLU> m_kodlu;
    telemetri::SifreliPaket m_paket;
    bool m_icinde = false;
    bool m_tasti = false;
};

} // namespace kupuydu::alt_sistemler
