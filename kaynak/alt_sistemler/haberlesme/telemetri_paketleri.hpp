/**
 * @file    telemetri_paketleri.hpp
 * @brief   Uydunun gönderdiği beş paketin yüklerini hazırlar.
 *
 * @gereksinim G-05
 * @bagimlilik rtos/yigin_durumu.hpp, telemetri/paket.hpp, telemetri/telemetri_kaydi.hpp,
 * alt_sistemler/guc/guc_yonetimi.hpp
 */
#pragma once

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "ortak/sonuc.hpp"
#include "rtos/yigin_durumu.hpp"
#include "telemetri/paket.hpp"
#include "telemetri/telemetri_kaydi.hpp"

#include <cstdint>

namespace kupuydu::alt_sistemler
{

struct DurumBilgisi
{
    uint32_t zamanMs = 0U;
    GucDurumu guc;
    bool faydaliYukAcik = false;
    uint32_t atilanKayit = 0U;     // Telemetri kuyruğu dolduğu için atılan ölçümler.
    uint32_t bozukCerceve = 0U;    // Yerden gelip çözülemeyen çerçeveler.
    uint32_t reddedilenPaket = 0U; // Yolda bozulmamış ama sahte, eski veya tekrarlanmış komut paketleri.
};

// | zaman 4 | mod 1 | bayraklar 1 (bit 0 güneşte, bit 1 faydalı yük açık) | doluluk binde 2 | ölçüm sonucu 1
// | | atılan kayıt 4 | bozuk çerçeve 4 | reddedilen paket 4 | 3 kanal x (gerilim mV 4, akım uA 4) |
[[nodiscard]] telemetri::Yuk durumYuku(const DurumBilgisi& bilgi) noexcept;

// | zaman 4 | sonuç 1 | sıcaklık 0,1 C 4 | basınç Pa 4 |
[[nodiscard]] telemetri::Yuk faydaliYukYuku(const telemetri::TelemetriKaydi& kayit) noexcept;

// | komutun sayacı 8 | komutun türü 1 | sonuç 1 |
[[nodiscard]] telemetri::Yuk cevapYuku(const telemetri::Paket& komut, Sonuc sonuc) noexcept;

// | zaman 4 | kalan bayt 2 | toplam bayt 2 | görev adı 1-15, sonlandırıcısız |
// Ad gönderildiği için yer istasyonunun görev listesini bilmesi gerekmez.
[[nodiscard]] telemetri::Yuk yiginYuku(uint32_t zamanMs, const rtos::YiginDurumu& yigin) noexcept;

// | zaman 4 | 3 yük x (kesik 1 | olay sayısı 4 | son olayın akımı uA 4) |
// Olay değil durum gönderilir: kaybolan paketin bilgisini sonraki paket de taşır.
[[nodiscard]] telemetri::Yuk yukKorumasiYuku(uint32_t zamanMs, const YukKorumaDurumlari& yukler) noexcept;

} // namespace kupuydu::alt_sistemler
