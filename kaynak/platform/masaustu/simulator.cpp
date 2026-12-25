/**
 * @file    simulator.cpp
 * @brief   D1, D2 ve D3 deneylerini çalıştırıp CSV üreten komut satırı programı.
 *
 * @details Kullanım (proje kökünden): kupuydu_simulator [d1|d2|d3|hepsi] [seed]
 *
 * @gereksinim G-02, G-03
 * @bagimlilik platform/masaustu altındaki deney dosyaları
 */
#include "platform/masaustu/csv_yazici.hpp"
#include "platform/masaustu/deney_d1.hpp"
#include "platform/masaustu/deney_d2.hpp"
#include "platform/masaustu/deney_d3.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>

namespace
{

using namespace kupuydu;
using namespace kupuydu::masaustu;

constexpr uint64_t VARSAYILAN_SEED = 20261225U;
const std::string CIKTI_KLASORU = "olcumler/ham/";

// Gerçek LEO oranları (bit başına günde yaklaşık 1e-7 ile 1e-6) 1e6 kat hızlandırılmıştır (DEGERLENDIRME §3).
constexpr std::array<double, 3> D2_HATA_ORANLARI = {1e-6, 3e-6, 1e-5};
constexpr std::array<double, 6> D2_TARAMA_ARALIKLARI_S = {10.0, 30.0, 100.0, 300.0, 1000.0, 3000.0};
constexpr std::array<double, 6> D3_HATA_ORANLARI = {1e-6, 3e-6, 1e-5, 3e-5, 1e-4, 3e-4};

template <typename... Alanlar> std::string csvSatiri(const Alanlar&... alanlar)
{
    std::ostringstream akis;
    akis.precision(9);
    const char* ayrac = "";
    ((akis << ayrac << alanlar, ayrac = ","), ...);
    return akis.str();
}

bool calistirD1(uint64_t seed)
{
    const D1Ayar ayar;
    std::ostringstream yapilandirma;
    yapilandirma << "kod=SECDED(39,32); veri_kelimesi=" << ayar.veriKelimesi
                 << "; 1_ve_2_bit=tamami; 3_bit_ornek=" << ayar.ucluOrnek;
    CsvYazici csv;
    if (csv.ac(CIKTI_KLASORU + "d1_ecc.csv",
               {"D1", "Hamming SECDED dogrulugu", yapilandirma.str(),
                "cevrilen_bit,deneme,duzeltildi,algilandi,yanlis_duzeltildi,fark_edilmedi", seed}) !=
        Sonuc::BASARILI)
    {
        return false;
    }
    for (const D1Satiri& s : deneyD1(ayar, seed))
    {
        csv.satir(csvSatiri(s.cevrilenBit, s.deneme, s.duzeltildi, s.algilandi, s.yanlisDuzeltildi,
                            s.farkEdilmedi));
    }
    return csv.kapat() == Sonuc::BASARILI;
}

bool calistirD2(uint64_t seed)
{
    const D2Ayar ayar;
    std::ostringstream yapilandirma;
    yapilandirma << "ecc=acik; scrubbing=acik; kelime=" << ayar.kelimeSayisi << "; kosu=" << ayar.kosuSayisi
                 << "; hizlandirma=1e6";
    CsvYazici csv;
    if (csv.ac(
            CIKTI_KLASORU + "d2_scrubbing.csv",
            {"D2", "Tarama araliginin kurtarilamayan hata oranina etkisi", yapilandirma.str(),
             "hata_orani_bit_s,tarama_araligi_s,tarama_sayisi,toplam_sure_s,enjekte_edilen,algilanan_kayip,"
             "sessiz_kayip,kayip_orani_s,teorik_oran_s",
             seed}) != Sonuc::BASARILI)
    {
        return false;
    }
    uint64_t akis = 0U;
    for (const double hataOrani : D2_HATA_ORANLARI)
    {
        for (const double aralik : D2_TARAMA_ARALIKLARI_S)
        {
            const D2Satiri s = deneyD2(ayar, hataOrani, aralik, seed, akis);
            ++akis;
            csv.satir(csvSatiri(s.hataOrani, s.taramaAraligiS, s.taramaSayisi, s.toplamSureS, s.enjekteEdilen,
                                s.algilananKayip, s.sessizKayip, s.kayipOrani, s.teorikOran));
        }
    }
    return csv.kapat() == Sonuc::BASARILI;
}

bool calistirD3(uint64_t seed)
{
    const D3Ayar ayar;
    std::ostringstream yapilandirma;
    yapilandirma << "degisken=5; kosu=" << ayar.kosuSayisi << "; kosu_suresi_s=" << ayar.kosuSuresiS
                 << "; okuma_araligi_s=1; onarim_araligi_s=" << ayar.onarimAraligiS;
    CsvYazici csv;
    if (csv.ac(CIKTI_KLASORU + "d3_tmr.csv",
               {"D3", "Veri TMR etkinligi", yapilandirma.str(),
                "hata_orani_bit_s,yapilandirma,okuma,sessiz_yanlis,duzeltilemedi,sessiz_standart_hata,"
                "basarisiz_standart_hata",
                seed}) != Sonuc::BASARILI)
    {
        return false;
    }
    uint64_t akis = 0U;
    for (const double hataOrani : D3_HATA_ORANLARI)
    {
        const D3Sonucu s = deneyD3(ayar, hataOrani, seed, akis);
        ++akis;
        const auto yaz = [&](const char* ad, const D3Ozeti& ozet)
        {
            csv.satir(csvSatiri(hataOrani, ad, ozet.toplam.okuma, ozet.toplam.sessizYanlis,
                                ozet.toplam.duzeltilemedi, ozet.sessizHata, ozet.basarisizHata));
        };
        yaz("korumasiz", s.korumasiz);
        yaz("tmr", s.tmr);
        yaz("tmr_onarimli", s.tmrOnarimli);
    }
    return csv.kapat() == Sonuc::BASARILI;
}

bool calistir(const char* ad, bool (*deney)(uint64_t), uint64_t seed)
{
    std::printf("%s calisiyor...\n", ad);
    std::fflush(stdout);
    const bool tamam = deney(seed);
    std::printf("%s %s\n", ad,
                tamam ? "tamam." : "BASARISIZ: CSV yazilamadi. Program proje kokunden calistirilmali.");
    return tamam;
}

} // namespace

int main(int argc, char** argv)
{
    const std::string secim = (argc > 1) ? argv[1] : "hepsi";
    const uint64_t seed = (argc > 2) ? std::strtoull(argv[2], nullptr, 10) : VARSAYILAN_SEED;
    const bool hepsi = (secim == "hepsi");
    if (!hepsi && (secim != "d1") && (secim != "d2") && (secim != "d3"))
    {
        std::printf("Kullanim: kupuydu_simulator [d1|d2|d3|hepsi] [seed]\n");
        return EXIT_FAILURE;
    }

    bool tamam = true;
    if (hepsi || (secim == "d1"))
    {
        tamam = calistir("D1", calistirD1, seed) && tamam;
    }
    if (hepsi || (secim == "d2"))
    {
        tamam = calistir("D2", calistirD2, seed) && tamam;
    }
    if (hepsi || (secim == "d3"))
    {
        tamam = calistir("D3", calistirD3, seed) && tamam;
    }
    return tamam ? EXIT_SUCCESS : EXIT_FAILURE;
}
