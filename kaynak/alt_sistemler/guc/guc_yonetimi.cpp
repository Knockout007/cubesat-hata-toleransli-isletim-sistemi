/**
 * @file    guc_yonetimi.cpp
 * @brief   GucYonetimi sınıfının gerçeklemesi.
 *
 * @bagimlilik alt_sistemler/guc/guc_yonetimi.hpp
 */
#include "alt_sistemler/guc/guc_yonetimi.hpp"

#include <algorithm>

namespace kupuydu::alt_sistemler
{

namespace
{

int32_t gucUw(const driver::GucOlcumu& olcum) noexcept
{
    constexpr int64_t MV_CARPI_UA_BOLU_UW = 1000;
    const int64_t guc = (static_cast<int64_t>(olcum.gerilimMv) * olcum.akimUa) / MV_CARPI_UA_BOLU_UW;
    return static_cast<int32_t>(std::max<int64_t>(guc, 0)); // Kapalı yükte gürültü eksi akım gösterebilir.
}

} // namespace

GucYonetimi::GucYonetimi(driver::IGucOlcer& olcer, YukAnahtarlari& yukler, IKilit& kilit) noexcept
    : m_olcer(olcer), m_yukler(yukler), m_kilit(kilit), m_batarya(kilit), m_mod(GucModu::NORMAL, kilit),
      m_sinir(GucModu::NORMAL, kilit), m_faydaliYukIstegi(YukIstegi::ACIK, kilit)
{
}

Sonuc GucYonetimi::olc(uint32_t gecenMs) noexcept
{
    std::array<driver::GucOlcumu, driver::IGucOlcer::KANAL_SAYISI> kanallar{};
    Sonuc sonuc = Sonuc::BASARILI;
    int32_t tuketimUw = 0;
    for (uint32_t kanal = 0U; (kanal < kanallar.size()) && (sonuc == Sonuc::BASARILI); ++kanal)
    {
        sonuc = m_olcer.oku(kanal, kanallar[kanal]);
        tuketimUw += gucUw(kanallar[kanal]);
    }
    if (sonuc != Sonuc::BASARILI)
    {
        tuketimUw = static_cast<int32_t>(kanallar.size()) * VARSAYILAN_YUK_UW;
    }
    m_batarya.ilerlet(gecenMs, tuketimUw, m_guneste);

    const KilitKoruyucu koruyucu(m_kilit);
    m_asiriAkim.ilerlet(gecenMs, (sonuc == Sonuc::BASARILI) ? &kanallar : nullptr);
    m_olcumSonucu = sonuc;
    if (sonuc == Sonuc::BASARILI)
    {
        m_kanallar = kanallar;
    }
    return sonuc;
}

KararGirdisi GucYonetimi::girdi() noexcept
{
    return {mod(), guvenliOku(m_sinir), m_batarya.dolulukBinde()};
}

void GucYonetimi::uygula(GucModu mod) noexcept
{
    const GucModu gecerli = enKisitli(mod, GucModu::NORMAL); // Geçersiz değer GUVENLI olur.
    m_mod.yaz(gecerli);
    m_yukler.uygula(gecerli, faydaliYukIstendiMi(), asiriAkimOku());
}

GucModu GucYonetimi::mod() noexcept
{
    return guvenliOku(m_mod);
}

void GucYonetimi::sinirla(GucModu enSerbest) noexcept
{
    m_sinir.yaz(enSerbest);
}

void GucYonetimi::faydaliYukuAc(bool ac) noexcept
{
    m_faydaliYukIstegi.yaz(ac ? YukIstegi::ACIK : YukIstegi::KAPALI);
}

bool GucYonetimi::faydaliYukAcikMi() noexcept
{
    return faydaliYukIstendiMi() && YukAnahtarlari::faydaliYukeIzinVarMi(mod()) &&
           !asiriAkimOku().kesikMi(YukKanali::FAYDALI_YUK);
}

bool GucYonetimi::faydaliYukIstendiMi() noexcept
{
    YukIstegi istek = YukIstegi::KAPALI;
    static_cast<void>(m_faydaliYukIstegi.oku(istek)); // DUZELTILEMEDI'de KAPALI kalır (KOD_STANDART §6).
    return istek == YukIstegi::ACIK;
}

void GucYonetimi::guneseAl(bool guneste) noexcept
{
    const KilitKoruyucu koruyucu(m_kilit);
    m_guneste = guneste;
}

GucDurumu GucYonetimi::durum() noexcept
{
    GucDurumu durum;
    durum.mod = mod();
    durum.dolulukBinde = m_batarya.dolulukBinde();
    durum.guneste = m_guneste;
    const KilitKoruyucu koruyucu(m_kilit);
    durum.olcumSonucu = m_olcumSonucu;
    durum.kanallar = m_kanallar;
    return durum;
}

YukKorumaDurumlari GucYonetimi::yukKorumasi() noexcept
{
    return asiriAkimOku().durumlar();
}

AsiriAkimKorumasi GucYonetimi::asiriAkimOku() noexcept
{
    const KilitKoruyucu koruyucu(m_kilit);
    return m_asiriAkim;
}

GucModu GucYonetimi::guvenliOku(hata_tolerans::PaylasilanTmr<GucModu>& degisken) noexcept
{
    GucModu deger = GucModu::GUVENLI;
    static_cast<void>(degisken.oku(deger)); // DUZELTILEMEDI'de GUVENLI kalır (KOD_STANDART §6).
    return deger;
}

} // namespace kupuydu::alt_sistemler
