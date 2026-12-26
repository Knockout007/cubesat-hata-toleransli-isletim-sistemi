/**
 * @file    test_haberlesme.cpp
 * @brief   HaberlesmeTask ve paylaşılan seri portun gerçek FreeRTOS üzerinde denenmesi (PC).
 *
 * @details Aynı anda bir görev sürekli log yazar; gönderilen her çerçeve yine de sağlam çıkmalıdır. Sonra
 *          görev önce okurken, sonra gönderimin ortasında silinip yeniden başlatılır.
 */
#include "rtos_test_ortak.hpp"

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "alt_sistemler/haberlesme/cerceve_ayirici.hpp"
#include "alt_sistemler/haberlesme/haberlesme_task.hpp"
#include "platform/masaustu/sahte_gpio.hpp"
#include "rtos/bayt_kanali.hpp"
#include "rtos/kritik_bolge.hpp"
#include "rtos/log_task.hpp"
#include "rtos/paylasilan_uart.hpp"
#include "telemetri/telemetri_kuyrugu.hpp"

#include <algorithm>
#include <atomic>
#include <string>

using kupuydu::Sonuc;
using kupuydu::alt_sistemler::CerceveAyirici;
using kupuydu::alt_sistemler::GucModu;
using kupuydu::alt_sistemler::GucYonetimi;
using kupuydu::alt_sistemler::HaberlesmeTask;
using kupuydu::alt_sistemler::YukAnahtarlari;
using kupuydu::masaustu::SahteGpio;
using kupuydu::rtos::BaytKanali;
using kupuydu::rtos::KritikBolge;
using kupuydu::rtos::LogTask;
using kupuydu::rtos::PaylasilanUart;
using kupuydu::rtos::Task;
using kupuydu::rtos::TaskYigini;
using kupuydu::telemetri::Cerceve;
using kupuydu::telemetri::cerceveYap;
using kupuydu::telemetri::Paket;
using kupuydu::telemetri::PaketTuru;
using kupuydu::telemetri::TelemetriKuyrugu;
using rtos_test::bekle;

namespace
{

constexpr uint32_t CEVAP_MS = 200U;

// Gönderimi parçalara böler ve arada uyur; port paylaşılmasaydı log ile paketler birbirine karışırdı.
// Kart gibi, yarıda kalan gönderimden sonra kurtarılana kadar meşgul kalır.
class YavasUart final : public kupuydu::driver::IUart
{
  public:
    Sonuc gonder(const uint8_t* veri, uint32_t uzunluk) noexcept override
    {
        if (mesgul.exchange(true))
        {
            ++mesgulSayisi;
            return Sonuc::DONANIM_HATASI;
        }
        for (uint32_t i = 0U; i < uzunluk; ++i)
        {
            if (((i % 16U) == 0U) || takili)
            {
                do
                {
                    vTaskDelay(1U);
                } while (takili);
            }
            if (boyut < sizeof(bellek))
            {
                bellek[boyut] = veri[i];
                ++boyut;
            }
        }
        mesgul = false;
        return Sonuc::BASARILI;
    }

    void gondermeyiKurtar() noexcept override
    {
        ++kurtarma;
        mesgul = false;
    }

    uint8_t bellek[32'768] = {};
    std::atomic<uint32_t> boyut{0U};
    std::atomic<uint32_t> mesgulSayisi{0U};
    std::atomic<uint32_t> kurtarma{0U};
    std::atomic<bool> mesgul{false};
    std::atomic<bool> takili{false};
};

class SahteOlcer final : public kupuydu::driver::IGucOlcer
{
  public:
    Sonuc oku(uint32_t, kupuydu::driver::GucOlcumu&) noexcept override { return Sonuc::DONANIM_HATASI; }
};

constexpr uint32_t YIGIN_KELIME = 1024U;
TaskYigini<YIGIN_KELIME> s_logYigini;
TaskYigini<YIGIN_KELIME> s_gurultuYigini;
TaskYigini<YIGIN_KELIME> s_haberlesmeYigini;
TaskYigini<YIGIN_KELIME> s_hakemYigini;

YavasUart s_uart;
PaylasilanUart s_ortakUart(s_uart);
LogTask s_log(s_ortakUart, 1U, s_logYigini);
SahteOlcer s_olcer;
SahteGpio s_pinler[3];
YukAnahtarlari s_yukler(s_pinler[0], s_pinler[1], s_pinler[2]);
KritikBolge s_kritikBolge;
GucYonetimi s_guc(s_olcer, s_yukler, s_kritikBolge);
TelemetriKuyrugu s_kuyruk;
BaytKanali s_yerdenGelen;
BaytKanali s_enjektor;
HaberlesmeTask s_haberlesme(2U, s_haberlesmeYigini,
                            {s_yerdenGelen, s_ortakUart, s_guc, s_kuyruk, &s_enjektor});

class GurultuTask final : public Task
{
  public:
    GurultuTask() noexcept : Task("Gurultu", 3U, s_gurultuYigini) {}

  private:
    void calis() noexcept override
    {
        for (;;)
        {
            static_cast<void>(s_log.yaz(kupuydu::SatirYazici().metin("[gurultu] log satiri log satiri")));
            vTaskDelay(pdMS_TO_TICKS(10U));
        }
    }
};

GurultuTask s_gurultu;

class HakemTask final : public Task
{
  public:
    HakemTask() noexcept : Task("Hakem", 4U, s_hakemYigini) {}

  private:
    // Karttan gelen her şeyin özeti. Metin, çerçeveler çıkarıldıktan sonra kalandır.
    struct Ozet
    {
        uint32_t durum = 0U;
        uint32_t olcum = 0U;
        uint32_t cevap = 0U;
        uint32_t bozuk = 0U;
        uint32_t siraAtlamasi = 0U;
        Paket sonCevap;
        std::string metin;
    };

    void calis() noexcept override
    {
        komutlariDene();
        bozukCerceveyiDene();
        enjektoruDene();
        olcumleriDene();
        const Ozet ozet = oku();
        bekle(ozet.durum >= 2U, "Durum paketi saniyede bir geliyor");
        bekle((ozet.bozuk == 0U) && (ozet.siraAtlamasi == 0U), "Log ile karisan veya kaybolan paket yok");
        bekle(satirlarSaglamMi(ozet.metin), "Log satirlari da bolunmedi");
        bekle(s_uart.mesgulSayisi == 0U, "Porta ayni anda iki gorev girmedi");

        okurkenBaslatmayiDene();
        gonderirkenBaslatmayiDene();
        rtos_test::programiBitir();
    }

    static Ozet oku()
    {
        Ozet ozet;
        CerceveAyirici ayirici;
        uint32_t beklenen = 0U;
        const uint32_t boyut = s_uart.boyut;
        for (uint32_t i = 0U; i < boyut; ++i)
        {
            switch (ayirici.ekle(s_uart.bellek[i]))
            {
            case CerceveAyirici::Olay::METIN:
                ozet.metin += static_cast<char>(s_uart.bellek[i]);
                break;
            case CerceveAyirici::Olay::PAKET:
                ozet.siraAtlamasi += (ayirici.paket().sira == beklenen) ? 0U : 1U;
                beklenen = ayirici.paket().sira + 1U;
                paketiSay(ayirici.paket(), ozet);
                break;
            case CerceveAyirici::Olay::BOZUK:
                ++ozet.bozuk;
                break;
            default:
                break;
            }
        }
        return ozet;
    }

    static void paketiSay(const Paket& paket, Ozet& ozet)
    {
        switch (paket.tur)
        {
        case PaketTuru::DURUM:
            ++ozet.durum;
            break;
        case PaketTuru::FAYDALI_YUK:
            ++ozet.olcum;
            break;
        case PaketTuru::CEVAP:
            ++ozet.cevap;
            ozet.sonCevap = paket;
            break;
        default:
            break;
        }
    }

    // Sondaki satır henüz yazılıyor olabilir, ona bakılmaz.
    static bool satirlarSaglamMi(const std::string& metin)
    {
        const std::string satir = "[gurultu] log satiri log satiri\r\n";
        const std::size_t tam = metin.size() / satir.size();
        for (std::size_t i = 0U; i < tam; ++i)
        {
            if (metin.compare(i * satir.size(), satir.size(), satir) != 0)
            {
                return false;
            }
        }
        return tam > 10U;
    }

    static void gonder(const Cerceve& cerceve, uint32_t bozukYer = 0U)
    {
        for (uint32_t i = 0U; i < cerceve.boyut(); ++i)
        {
            const uint8_t bayt = cerceve.veri()[i];
            const bool boz = (bozukYer != 0U) && (i == bozukYer);
            static_cast<void>(s_yerdenGelen.ekle(boz ? static_cast<uint8_t>(bayt ^ 0x20U) : bayt));
        }
    }

    // Dönüş: komuta tam bir cevap geldiyse ve cevap bu komuta aitse, içindeki sonuç.
    static Sonuc komutVer(PaketTuru tur, const std::string& yuk)
    {
        static uint16_t sira = 100U;
        ++sira;
        const uint32_t once = oku().cevap;
        Paket paket{tur, sira, {}};
        for (const char bayt : yuk)
        {
            static_cast<void>(paket.yuk.ekle(static_cast<uint8_t>(bayt)));
        }
        gonder(cerceveYap(paket));
        vTaskDelay(pdMS_TO_TICKS(CEVAP_MS));
        const Ozet ozet = oku();
        const uint8_t* cevap = ozet.sonCevap.yuk.veri();
        const bool bizim = (ozet.cevap == once + 1U) && ((cevap[0] | (cevap[1] << 8)) == sira);
        return bizim ? static_cast<Sonuc>(cevap[3]) : Sonuc::ZAMAN_ASIMI;
    }

    static void komutlariDene()
    {
        bekle(komutVer(PaketTuru::MOD_SINIRLA, "\2") == Sonuc::BASARILI, "Mod komutu kabul edildi");
        bekle(kararVer(s_guc.girdi()) == GucModu::GUVENLI, "Mod komutu guc birimine ulasti");
        bekle(komutVer(PaketTuru::MOD_SINIRLA, "\7") == Sonuc::GECERSIZ_PARAMETRE, "Olmayan mod reddedildi");
        bekle(kararVer(s_guc.girdi()) == GucModu::GUVENLI, "Reddedilen komut hicbir seyi degistirmedi");

        const std::string kapat(1U, '\0');
        bekle(komutVer(PaketTuru::FAYDALI_YUKU_AC, kapat) == Sonuc::BASARILI,
              "Faydali yuk komutu kabul edildi");
        bekle(!s_guc.faydaliYukAcikMi(), "Faydali yuk komutla kapandi");
        bekle(komutVer(PaketTuru::GUNESE_AL, kapat) == Sonuc::BASARILI, "Gunes komutu kabul edildi");
        bekle(!s_guc.durum().guneste, "Uydu golgede");

        const uint32_t once = oku().durum;
        bekle(komutVer(PaketTuru::DURUM_ISTE, "") == Sonuc::BASARILI, "Durum istegi kabul edildi");
        bekle(oku().durum > once, "Durum paketi hemen geldi");
    }

    static void bozukCerceveyiDene()
    {
        const uint32_t cevap = oku().cevap;
        gonder(cerceveYap({PaketTuru::DURUM_ISTE, 1U, {}}), 3U);
        vTaskDelay(pdMS_TO_TICKS(CEVAP_MS));
        bekle(s_haberlesme.bozukCerceveSayisi() == 1U, "Bozuk cerceve sayildi");
        bekle(oku().cevap == cevap, "Bozuk cerceveye cevap verilmedi");
        bekle(komutVer(PaketTuru::DURUM_ISTE, "") == Sonuc::BASARILI, "Sonraki komut calisti");
    }

    static std::string enjektoreGelen()
    {
        std::string metin;
        uint8_t bayt = 0U;
        while (s_enjektor.al(bayt, 0U) == Sonuc::BASARILI)
        {
            metin += static_cast<char>(bayt);
        }
        return metin;
    }

    static void enjektoruDene()
    {
        bekle(komutVer(PaketTuru::HATA_ENJEKTE_ET, "hata girdi 1") == Sonuc::BASARILI,
              "Enjeksiyon paketi alindi");
        bekle(enjektoreGelen() == "hata girdi 1\n", "Paketteki komut enjektore ulasti");
        for (const char harf : std::string("hata dongu\n"))
        {
            static_cast<void>(s_yerdenGelen.ekle(static_cast<uint8_t>(harf)));
        }
        vTaskDelay(pdMS_TO_TICKS(CEVAP_MS));
        bekle(enjektoreGelen() == "hata dongu\n", "Elle yazilan komut da enjektore ulasti");
    }

    static void olcumleriDene()
    {
        for (uint32_t i = 0U; i < 5U; ++i)
        {
            s_kuyruk.ekle({i, Sonuc::BASARILI, {250, 101'325}});
        }
        vTaskDelay(pdMS_TO_TICKS(HaberlesmeTask::PERIYOT_MS + CEVAP_MS));
        bekle(oku().olcum == 5U, "Kuyruktaki olcumlerin hepsi gonderildi");
    }

    static void okurkenBaslatmayiDene()
    {
        bekle(s_haberlesme.yenidenBaslat() == Sonuc::BASARILI, "Gorev okurken yeniden baslatildi");
        bekle(komutVer(PaketTuru::DURUM_ISTE, "") == Sonuc::BASARILI, "Yeniden baslayan gorev komut aliyor");
    }

    static void gonderirkenBaslatmayiDene()
    {
        // Görev, cevabı gönderirken takılana kadar beklenir. Log de takılmasın diye önce susturulur.
        vTaskSuspend(xTaskGetHandle("Gurultu"));
        vTaskDelay(pdMS_TO_TICKS(CEVAP_MS));
        s_uart.takili = true;
        gonder(cerceveYap({PaketTuru::DURUM_ISTE, 1U, {}}));
        vTaskDelay(pdMS_TO_TICKS(CEVAP_MS));
        bekle(s_uart.mesgul, "Gorev gonderimin ortasinda");
        const uint32_t kurtarma = s_uart.kurtarma;
        bekle(s_haberlesme.yenidenBaslat() == Sonuc::BASARILI, "Gorev gonderirken yeniden baslatildi");
        s_uart.takili = false;
        bekle(komutVer(PaketTuru::DURUM_ISTE, "") == Sonuc::BASARILI, "Gorev yine komut alip cevap veriyor");
        bekle(s_uart.kurtarma == kurtarma + 1U, "Port bir kez kurtarildi");
        const std::size_t metin = oku().metin.size();
        vTaskResume(xTaskGetHandle("Gurultu"));
        vTaskDelay(pdMS_TO_TICKS(CEVAP_MS));
        bekle(oku().metin.size() > metin, "Log da portu kullanabiliyor");
    }
};

HakemTask s_hakem;

} // namespace

int main()
{
    s_guc.uygula(GucModu::NORMAL);
    s_log.kuyruguKur();
    s_kuyruk.kur();
    s_yerdenGelen.kur();
    s_enjektor.kur();
    bekle(s_log.baslat() == Sonuc::BASARILI, "Log basladi");
    bekle(s_haberlesme.baslat() == Sonuc::BASARILI, "Haberlesme basladi");
    bekle(s_gurultu.baslat() == Sonuc::BASARILI, "Gurultu basladi");
    bekle(s_hakem.baslat() == Sonuc::BASARILI, "Hakem basladi");

    vTaskStartScheduler();
    return EXIT_FAILURE; // Buraya yalnızca FreeRTOS başlayamazsa gelinir.
}
