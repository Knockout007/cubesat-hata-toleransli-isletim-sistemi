/**
 * @file    guc_oylayici_task.cpp
 * @brief   GucOylayiciTask sınıfının gerçeklemesi.
 *
 * @bagimlilik alt_sistemler/guc/guc_oylayici_task.hpp, ortak/satir_yazici.hpp
 */
#include "alt_sistemler/guc/guc_oylayici_task.hpp"

#include "ortak/satir_yazici.hpp"

namespace kupuydu::alt_sistemler
{

namespace
{

char oyHarfi(GucModu mod) noexcept
{
    const uint8_t sira = static_cast<uint8_t>(mod);
    return (mod <= GucModu::GUVENLI) ? static_cast<char>('0' + sira) : '?';
}

} // namespace

void GucOylayiciTask::calis() noexcept
{
    TickType_t sonUyanma = xTaskGetTickCount();
    uint32_t oncekiMs = simdiMs();
    Oylayici oylayici;
    m_yanlisOylar.fill(0U);
    for (;;)
    {
        const uint32_t simdi = simdiMs();
        static_cast<void>(m_guc.olc(simdi - oncekiMs)); // Ölçüm hatasını GucYonetimi güvenli yönde karşılar.
        oncekiMs = simdi;

        ++m_tur;
        m_kanal.dagit({m_tur, m_guc.girdi()});
        OyHarfleri harfler{};
        oylariTopla(oylayici, harfler);

        GucModu karar = GucModu::GUVENLI; // Çoğunluk yoksa değişmez (KOD_STANDART §6).
        const Sonuc sonuc = oylayici.turuBitir(karar);
        m_guc.uygula(karar);
        yukOlaylariniYaz();
        suphelileriBul(oylayici, harfler);
        turuYaz(sonuc, karar, harfler);

        kalpAtisi();
        periyotBekle(sonUyanma, PERIYOT_MS);
    }
}

void GucOylayiciTask::oylariTopla(Oylayici& oylayici, OyHarfleri& harfler) noexcept
{
    harfler.fill(OY_YOK);
    const uint32_t baslangic = simdiMs();
    uint32_t gelen = 0U;
    uint32_t gecen = 0U;
    while ((gelen < KararKanali::CALISAN_KOPYA) && (gecen < OY_BEKLEME_MS))
    {
        KararOyu oy;
        if (m_kanal.oyAl(oy, OY_BEKLEME_MS - gecen) && (oy.tur == m_tur) &&
            (oylayici.oyVer(oy.kopya, oy.karar) == Sonuc::BASARILI))
        {
            // Aynı kopyanın ikinci oyu, gelmeyen bir kopyanın yerini tutmasın.
            gelen += (harfler[oy.kopya] == OY_YOK) ? 1U : 0U;
            harfler[oy.kopya] = oyHarfi(oy.karar);
        }
        gecen = simdiMs() - baslangic;
    }
}

void GucOylayiciTask::suphelileriBul(const Oylayici& oylayici, const OyHarfleri& harfler) noexcept
{
    for (uint32_t kopya = 0U; kopya < KararKanali::KOPYA_SAYISI; ++kopya)
    {
        // Oy vermeyen kopya burada sayılmaz: kilitlenen görev kalp atışını da kestiği için denetleyici onu
        // zaten görür.
        const bool yanlis = oylayici.hataliMi(kopya) && (harfler[kopya] != OY_YOK);
        m_yanlisOylar[kopya] = yanlis ? (m_yanlisOylar[kopya] + 1U) : 0U;
        if (m_yanlisOylar[kopya] == SUPHE_SINIRI)
        {
            m_kanal.supheliYap(kopya);
        }
    }
}

void GucOylayiciTask::yukOlaylariniYaz() noexcept
{
    const YukKorumaDurumlari simdiki = m_guc.yukKorumasi();
    for (uint32_t kanal = 0U; kanal < YUK_SAYISI; ++kanal)
    {
        const YukKorumaDurumu& yuk = simdiki[kanal];
        if (yuk == m_yazilanYukler[kanal])
        {
            continue;
        }
        SatirYazici satir;
        satir.metin("[guc] ").metin(yukKanaliAdi(static_cast<YukKanali>(kanal)));
        if (yuk.kesik)
        {
            satir.metin(" asiri akim ").isaretliSayi(yuk.sonAkimUa).metin(" uA, yuk kesildi, olay ");
            satir.sayi(yuk.olaySayisi);
        }
        else
        {
            satir.metin(" yeniden acildi");
        }
        static_cast<void>(m_log.yaz(satir.metin(", zaman ").sayi(simdiMs()).metin(" ms")));
    }
    m_yazilanYukler = simdiki;
}

void GucOylayiciTask::turuYaz(Sonuc sonuc, GucModu karar, const OyHarfleri& harfler) noexcept
{
    SatirYazici satir;
    satir.metin("[oylama] tur ").sayi(m_tur).metin(", oylar");
    for (const char harf : harfler)
    {
        const std::array<char, 3U> metin{' ', harf, '\0'};
        satir.metin(metin.data());
    }
    satir.metin(", karar ").metin(gucModuAdi(karar));
    if (sonuc != Sonuc::BASARILI)
    {
        ++m_uyusmazlikSayisi;
        satir.metin((sonuc == Sonuc::DUZELTILDI) ? ", UYUSMAZLIK maskelendi" : ", UYUSMAZLIK cogunluk yok");
    }
    satir.metin(", zaman ").sayi(simdiMs()).metin(" ms");
    static_cast<void>(m_log.yaz(satir));
}

} // namespace kupuydu::alt_sistemler
