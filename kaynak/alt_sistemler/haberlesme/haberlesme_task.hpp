/**
 * @file    haberlesme_task.hpp
 * @brief   Yer istasyonuyla konuşan görev: komut alır, telemetri gönderir.
 *
 * @details Saniyede bir durum paketi, telemetri kuyruğunda biriken ölçümler ve bir görevin kalan yığını
 * gider; aşırı akım yüzünden bir yük kesilir veya açılırsa o da bildirilir. Çözülebilen her komuta sonucunu
 * bildiren bir CEVAP paketi döner. Bozuk çerçeveye ve sahte, eski veya tekrarlanmış komuta cevap verilmez,
 * yalnızca sayılır: kimden geldikleri bilinemez.
 *
 *          Bütün paketler şifrelidir (K-037). Sayaç alınamıyorsa paket gönderilmez; şifresiz yayına dönülmez.
 *
 *          Paket dışında gelen düz metin hata enjektörüne aktarılır (K-024). Uçuş derlemesinde enjektör
 *          yoktur; metin atılır, enjeksiyon komutu reddedilir.
 *
 * @gereksinim G-05, G-06, G-08
 * @bagimlilik alt_sistemler/haberlesme, alt_sistemler/guc/guc_yonetimi.hpp, telemetri/telemetri_kuyrugu.hpp,
 *             guvenlik/paket_muhru.hpp, guvenlik/komut_suzgeci.hpp,
 *             rtos/bayt_kanali.hpp, rtos/yigin_izleyici.hpp, rtos/task.hpp
 */
#pragma once

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "alt_sistemler/haberlesme/cerceve_ayirici.hpp"
#include "driver/i_bayt_alici.hpp"
#include "driver/i_uart.hpp"
#include "guvenlik/guvenli_kanal.hpp"
#include "guvenlik/komut_suzgeci.hpp"
#include "guvenlik/nonce_sayaci.hpp"
#include "guvenlik/paket_muhru.hpp"
#include "rtos/bayt_kanali.hpp"
#include "rtos/task.hpp"
#include "rtos/yigin_izleyici.hpp"
#include "telemetri/paket.hpp"
#include "telemetri/telemetri_kuyrugu.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace kupuydu::alt_sistemler
{

class HaberlesmeTask final : public rtos::Task
{
  public:
    static constexpr uint32_t PERIYOT_MS = 1000U;
    // Çerçevenin baytları arka arkaya gelir (115200 baud'da 87 us); bu kadar susan hat çerçeveyi yarım
    // bıraktı.
    static constexpr uint32_t CERCEVE_BOSLUGU_MS = 50U;

    struct Baglantilar
    {
        driver::IBaytAlici& alici;
        driver::IUart& uart;
        GucYonetimi& guc;
        telemetri::TelemetriKuyrugu& kuyruk;
        const guvenlik::GuvenliKanal& kanal;
        guvenlik::NonceSayaci& sayac;
        rtos::YiginIzleyici& yiginlar;
        rtos::BaytKanali* enjektor; // Enjektör yoksa nullptr.
    };

    template <std::size_t KELIME>
    HaberlesmeTask(UBaseType_t oncelik, rtos::TaskYigini<KELIME>& yigin, const Baglantilar& baglanti) noexcept
        : Task("Haberlesme", oncelik, yigin), m_baglanti(baglanti),
          m_muhur(baglanti.kanal, guvenlik::UYDU_KIMLIGI, guvenlik::YER_KIMLIGI), m_suzgec(baglanti.sayac)
    {
    }

    [[nodiscard]] uint32_t bozukCerceveSayisi() const noexcept { return m_bozukCerceve; }
    [[nodiscard]] uint32_t reddedilenPaketSayisi() const noexcept { return m_reddedilenPaket; }

  private:
    void calis() noexcept override;
    void baytBekle(CerceveAyirici& ayirici, uint32_t kalanMs) noexcept;
    void baytIsle(CerceveAyirici& ayirici, uint8_t bayt) noexcept;
    void paketiAc(const telemetri::SifreliPaket& paket) noexcept;
    void komutuIsle(const telemetri::Paket& komut) noexcept;
    [[nodiscard]] Sonuc uygula(const telemetri::Paket& komut) noexcept;
    [[nodiscard]] Sonuc enjektoreVer(const telemetri::Yuk& metin) noexcept;
    void durumGonder() noexcept;
    void olcumleriGonder() noexcept;
    void yiginGonder() noexcept;
    void yukKorumasiGonder() noexcept;
    void gonder(telemetri::PaketTuru tur, const telemetri::Yuk& yuk) noexcept;

    const Baglantilar m_baglanti;
    const guvenlik::PaketMuhru m_muhur;
    guvenlik::KomutSuzgeci m_suzgec; // Görev yeniden başlasa da sürer; eski komutlar yeniden geçerli olmasın.
    YukKorumaDurumlari m_gonderilenYukler{};
    std::atomic<uint32_t> m_bozukCerceve{0U};
    std::atomic<uint32_t> m_reddedilenPaket{0U};
};

} // namespace kupuydu::alt_sistemler
