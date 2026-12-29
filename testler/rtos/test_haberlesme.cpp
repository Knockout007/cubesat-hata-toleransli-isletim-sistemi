/**
 * @file    test_haberlesme.cpp
 * @brief   HaberlesmeTask ve paylaşılan seri portun gerçek FreeRTOS üzerinde denenmesi (PC).
 *
 * @details Aynı anda bir görev sürekli log yazar; gönderilen her çerçeve yine de sağlam çıkmalıdır. Hakem yer
 *          istasyonunun yerine geçer: komutları şifreler, telemetriyi çözer, saldırgan gibi de davranır.
 *          Sonra görev önce okurken, sonra gönderimin ortasında silinip yeniden başlatılır.
 */
#include "rtos_test_ortak.hpp"

#include "alt_sistemler/guc/guc_yonetimi.hpp"
#include "alt_sistemler/haberlesme/cerceve_ayirici.hpp"
#include "alt_sistemler/haberlesme/haberlesme_task.hpp"
#include "guvenlik/donem_defteri.hpp"
#include "guvenlik/guvenli_kanal.hpp"
#include "guvenlik/nonce_sayaci.hpp"
#include "guvenlik/paket_muhru.hpp"
#include "platform/masaustu/sahte_gpio.hpp"
#include "platform/masaustu/sahte_isaret_bellegi.hpp"
#include "rtos/bayt_kanali.hpp"
#include "rtos/kritik_bolge.hpp"
#include "rtos/log_task.hpp"
#include "rtos/paylasilan_uart.hpp"
#include "rtos/yigin_izleyici.hpp"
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
using kupuydu::guvenlik::Anahtar;
using kupuydu::guvenlik::DonemDefteri;
using kupuydu::guvenlik::GuvenliKanal;
using kupuydu::guvenlik::NonceSayaci;
using kupuydu::guvenlik::PaketMuhru;
using kupuydu::guvenlik::UYDU_KIMLIGI;
using kupuydu::guvenlik::YER_KIMLIGI;
using kupuydu::masaustu::SahteGpio;
using kupuydu::masaustu::SahteIsaretBellegi;
using kupuydu::rtos::BaytKanali;
using kupuydu::rtos::KritikBolge;
using kupuydu::rtos::LogTask;
using kupuydu::rtos::PaylasilanUart;
using kupuydu::rtos::Task;
using kupuydu::rtos::TaskYigini;
using kupuydu::rtos::YiginIzleyici;
using kupuydu::telemetri::Cerceve;
using kupuydu::telemetri::cerceveYap;
using kupuydu::telemetri::Paket;
using kupuydu::telemetri::PaketTuru;
using kupuydu::telemetri::SifreliPaket;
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
    Sonuc oku(uint32_t, kupuydu::driver::GucOlcumu& cikti) noexcept override
    {
        cikti = {3300, 46'000};
        return Sonuc::BASARILI;
    }
};

constexpr Anahtar ANAHTAR{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
constexpr Anahtar YABANCI_ANAHTAR{9, 9, 9};
constexpr GuvenliKanal KANAL(ANAHTAR);
constexpr GuvenliKanal YABANCI_KANAL(YABANCI_ANAHTAR);
constexpr PaketMuhru YER(KANAL, YER_KIMLIGI, UYDU_KIMLIGI);
SahteIsaretBellegi s_flash(8U);
DonemDefteri s_defter(s_flash);
NonceSayaci s_nonce(s_defter);
uint32_t s_donem = 0U;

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
YiginIzleyici s_yiginlar;
BaytKanali s_yerdenGelen;
BaytKanali s_enjektor;
HaberlesmeTask s_haberlesme(2U, s_haberlesmeYigini,
                            {s_yerdenGelen, s_ortakUart, s_guc, s_kuyruk, KANAL, s_nonce, s_yiginlar,
                             &s_enjektor});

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
        uint32_t yigin = 0U;
        uint32_t yukKorumasi = 0U;
        uint32_t cevap = 0U;
        uint32_t bozuk = 0U;
        uint32_t acilmayan = 0U;
        uint32_t sayacAtlamasi = 0U;
        Paket sonCevap;
        Paket sonYigin;
        Paket sonYukKorumasi;
        std::string metin;
    };

    void calis() noexcept override
    {
        komutlariDene();
        bozukCerceveyiDene();
        saldirilariDene();
        enjektoruDene();
        olcumleriDene();
        yukKorumasiniDene();
        const Ozet ozet = oku();
        bekle(ozet.durum >= 2U, "Durum paketi saniyede bir geliyor");
        const kupuydu::telemetri::Yuk& yigin = ozet.sonYigin.yuk;
        bekle((ozet.yigin >= 2U) && (yigin.boyut() == 18U) &&
                  (std::string(yigin.veri() + 8U, yigin.veri() + 18U) == "Haberlesme"),
              "Kalan yigin paketi gorevin adiyla geliyor");
        bekle((ozet.bozuk == 0U) && (ozet.sayacAtlamasi == 0U) && (ozet.acilmayan == 0U),
              "Log ile karisan veya kaybolan paket yok");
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
        uint64_t beklenen = (static_cast<uint64_t>(s_donem) << NonceSayaci::PAKET_BIT) + 1U;
        const uint32_t boyut = s_uart.boyut;
        for (uint32_t i = 0U; i < boyut; ++i)
        {
            switch (ayirici.ekle(s_uart.bellek[i]))
            {
            case CerceveAyirici::Olay::METIN:
                ozet.metin += static_cast<char>(s_uart.bellek[i]);
                break;
            case CerceveAyirici::Olay::PAKET:
                ozet.sayacAtlamasi += (ayirici.paket().baslik.sayac == beklenen) ? 0U : 1U;
                beklenen = ayirici.paket().baslik.sayac + 1U;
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

    static void paketiSay(const SifreliPaket& sifreli, Ozet& ozet)
    {
        Paket paket;
        if (YER.ac(sifreli, paket) != Sonuc::BASARILI)
        {
            ++ozet.acilmayan;
            return;
        }
        switch (paket.tur)
        {
        case PaketTuru::DURUM:
            ++ozet.durum;
            break;
        case PaketTuru::FAYDALI_YUK:
            ++ozet.olcum;
            break;
        case PaketTuru::YIGIN:
            ++ozet.yigin;
            ozet.sonYigin = paket;
            break;
        case PaketTuru::YUK_KORUMASI:
            ++ozet.yukKorumasi;
            ozet.sonYukKorumasi = paket;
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

    // Yer istasyonunun hazırladığı gibi: yükün başında uydunun dönemi, sonra komutun kendisi.
    static SifreliPaket komutYap(PaketTuru tur, const std::string& yuk, uint32_t donem = s_donem,
                                 const PaketMuhru& gonderen = YER)
    {
        ++s_komutSayaci;
        Paket paket{tur, s_komutSayaci, {}};
        for (uint32_t i = 0U; i < 4U; ++i)
        {
            static_cast<void>(paket.yuk.ekle(static_cast<uint8_t>(donem >> (8U * i))));
        }
        for (const char bayt : yuk)
        {
            static_cast<void>(paket.yuk.ekle(static_cast<uint8_t>(bayt)));
        }
        SifreliPaket sifreli;
        bekle(gonderen.muhurle(paket, sifreli) == Sonuc::BASARILI, "Komut sifrelendi");
        return sifreli;
    }

    // Dönüş: komuta tam bir cevap geldiyse ve cevap bu komuta aitse, içindeki sonuç.
    static Sonuc gonderVeCevabiAl(const SifreliPaket& komut)
    {
        const uint32_t once = oku().cevap;
        gonder(cerceveYap(komut));
        vTaskDelay(pdMS_TO_TICKS(CEVAP_MS));
        const Ozet ozet = oku();
        if ((ozet.cevap != once + 1U) || (ozet.sonCevap.yuk.boyut() != 10U))
        {
            return Sonuc::ZAMAN_ASIMI;
        }
        uint64_t sayac = 0U;
        for (uint32_t i = 0U; i < 8U; ++i)
        {
            sayac |= static_cast<uint64_t>(ozet.sonCevap.yuk.veri()[i]) << (8U * i);
        }
        return (sayac == komut.baslik.sayac) ? static_cast<Sonuc>(ozet.sonCevap.yuk.veri()[9])
                                             : Sonuc::ZAMAN_ASIMI;
    }

    static Sonuc komutVer(PaketTuru tur, const std::string& yuk)
    {
        return gonderVeCevabiAl(komutYap(tur, yuk));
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
        gonder(cerceveYap(komutYap(PaketTuru::DURUM_ISTE, "")), 3U);
        vTaskDelay(pdMS_TO_TICKS(CEVAP_MS));
        bekle(s_haberlesme.bozukCerceveSayisi() == 1U, "Bozuk cerceve sayildi");
        bekle(oku().cevap == cevap, "Bozuk cerceveye cevap verilmedi");
        bekle(komutVer(PaketTuru::DURUM_ISTE, "") == Sonuc::BASARILI, "Sonraki komut calisti");
    }

    // Her saldırı paketi yolda bozulmamıştır, CRC'si doğrudur. Uygulansaydı uydu güneşe çıkardı.
    static void saldiriReddedilmeli(const SifreliPaket& paket, const char* aciklama)
    {
        const uint32_t reddedilen = s_haberlesme.reddedilenPaketSayisi();
        const uint32_t bozuk = s_haberlesme.bozukCerceveSayisi();
        const bool cevapsiz = gonderVeCevabiAl(paket) == Sonuc::ZAMAN_ASIMI;
        bekle(cevapsiz && !s_guc.durum().guneste &&
                  (s_haberlesme.reddedilenPaketSayisi() == reddedilen + 1U) &&
                  (s_haberlesme.bozukCerceveSayisi() == bozuk),
              aciklama);
    }

    static void saldirilariDene()
    {
        const std::string ac(1U, '\1');
        const SifreliPaket kayit = komutYap(PaketTuru::GUNESE_AL, ac);
        bekle(gonderVeCevabiAl(kayit) == Sonuc::BASARILI, "Saldirganin kaydettigi komut once gecerliydi");
        bekle(komutVer(PaketTuru::GUNESE_AL, std::string(1U, '\0')) == Sonuc::BASARILI, "Uydu yine golgede");
        saldiriReddedilmeli(kayit, "Tekrarlanan komut reddedildi");

        SifreliPaket degisen = komutYap(PaketTuru::GUNESE_AL, ac);
        degisen.etiket[0] ^= 1U;
        saldiriReddedilmeli(degisen, "Etiketi degistirilen komut reddedildi");
        degisen = komutYap(PaketTuru::FAYDALI_YUKU_AC, ac);
        degisen.baslik.tur = PaketTuru::GUNESE_AL;
        saldiriReddedilmeli(degisen, "Basligi degistirilen komut reddedildi");

        constexpr PaketMuhru YABANCI(YABANCI_KANAL, YER_KIMLIGI, UYDU_KIMLIGI);
        saldiriReddedilmeli(komutYap(PaketTuru::GUNESE_AL, ac, s_donem, YABANCI),
                            "Yanlis anahtarli komut reddedildi");
        saldiriReddedilmeli(komutYap(PaketTuru::GUNESE_AL, ac, s_donem - 1U),
                            "Onceki acilistan kalan komut reddedildi");
        bekle(komutVer(PaketTuru::DURUM_ISTE, "") == Sonuc::BASARILI, "Saldirilardan sonra komut calisiyor");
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

    // Burada güç görevi yok, ölçüm turunu hakem atar.
    static void yukKorumasiniDene()
    {
        bekle(oku().yukKorumasi == 0U, "Olay yokken yuk korumasi paketi gitmiyor");
        static_cast<void>(s_guc.olc(1U));
        vTaskDelay(pdMS_TO_TICKS((2U * HaberlesmeTask::PERIYOT_MS) + CEVAP_MS));
        const Ozet ozet = oku();
        const kupuydu::telemetri::Yuk& yuk = ozet.sonYukKorumasi.yuk;
        bekle((ozet.yukKorumasi == 1U) && (yuk.boyut() == 31U) && (yuk.veri()[4] == 1U),
              "Kesilen yuk bir kez bildirildi");
        static_cast<void>(s_guc.olc(kupuydu::alt_sistemler::AsiriAkimKorumasi::BEKLEME_MS));
        vTaskDelay(pdMS_TO_TICKS(HaberlesmeTask::PERIYOT_MS + CEVAP_MS));
        const Ozet sonra = oku();
        bekle((sonra.yukKorumasi == 2U) && (sonra.sonYukKorumasi.yuk.veri()[4] == 0U),
              "Yeniden acilan yuk de bildirildi");
    }

    static void okurkenBaslatmayiDene()
    {
        const SifreliPaket kayit = komutYap(PaketTuru::DURUM_ISTE, "");
        bekle(gonderVeCevabiAl(kayit) == Sonuc::BASARILI, "Kaydedilen komut gecerliydi");
        bekle(s_haberlesme.yenidenBaslat() == Sonuc::BASARILI, "Gorev okurken yeniden baslatildi");
        saldiriReddedilmeli(kayit, "Yeniden baslayan gorev eski komutu reddediyor");
        bekle(komutVer(PaketTuru::DURUM_ISTE, "") == Sonuc::BASARILI, "Yeniden baslayan gorev komut aliyor");
    }

    static void gonderirkenBaslatmayiDene()
    {
        // Görev, cevabı gönderirken takılana kadar beklenir. Log de takılmasın diye önce susturulur.
        vTaskSuspend(xTaskGetHandle("Gurultu"));
        vTaskDelay(pdMS_TO_TICKS(CEVAP_MS));
        s_uart.takili = true;
        gonder(cerceveYap(komutYap(PaketTuru::DURUM_ISTE, "")));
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

    static inline uint64_t s_komutSayaci = 100U;
};

HakemTask s_hakem;

} // namespace

int main()
{
    bekle(s_nonce.yeniDonem(s_donem) == Sonuc::BASARILI, "Paket sayaci basladi");
    s_guc.uygula(GucModu::NORMAL);
    bekle(s_yiginlar.ekle(s_haberlesme) == Sonuc::BASARILI, "Yigin izleniyor");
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
