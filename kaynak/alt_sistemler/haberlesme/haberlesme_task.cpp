/**
 * @file    haberlesme_task.cpp
 * @brief   HaberlesmeTask sınıfının gerçeklemesi.
 *
 * @bagimlilik alt_sistemler/haberlesme/haberlesme_task.hpp, alt_sistemler/haberlesme/telemetri_paketleri.hpp,
 *             alt_sistemler/haberlesme/yer_komutu.hpp
 */
#include "alt_sistemler/haberlesme/haberlesme_task.hpp"

#include "alt_sistemler/haberlesme/telemetri_paketleri.hpp"
#include "alt_sistemler/haberlesme/yer_komutu.hpp"

#include <algorithm>

namespace kupuydu::alt_sistemler
{

void HaberlesmeTask::calis() noexcept
{
    CerceveAyirici ayirici;
    uint32_t sonGonderim = simdiMs();
    for (;;)
    {
        const uint32_t gecen = simdiMs() - sonGonderim;
        if (gecen < PERIYOT_MS)
        {
            baytBekle(ayirici, PERIYOT_MS - gecen);
            continue;
        }
        sonGonderim += gecen;
        durumGonder();
        olcumleriGonder();
        yiginGonder();
        yukKorumasiGonder();
        kalpAtisi();
    }
}

void HaberlesmeTask::baytBekle(CerceveAyirici& ayirici, uint32_t kalanMs) noexcept
{
    const uint32_t bekleme = ayirici.cerceveIcindeMi() ? std::min(kalanMs, CERCEVE_BOSLUGU_MS) : kalanMs;
    uint8_t bayt = 0U;
    switch (m_baglanti.alici.al(bayt, bekleme))
    {
    case Sonuc::BASARILI:
        baytIsle(ayirici, bayt);
        break;
    case Sonuc::ZAMAN_ASIMI:
        // Bekleme telemetri zamanı geldiği için kısa kesildiyse çerçeve hâlâ sürüyor olabilir.
        if ((bekleme == CERCEVE_BOSLUGU_MS) && ayirici.sifirla())
        {
            ++m_bozukCerceve;
        }
        break;
    default:
        vTaskDelay(pdMS_TO_TICKS(CERCEVE_BOSLUGU_MS)); // Alıcı bozuk: hemen dönen çağrı işlemciyi tüketmesin.
        break;
    }
}

void HaberlesmeTask::baytIsle(CerceveAyirici& ayirici, uint8_t bayt) noexcept
{
    switch (ayirici.ekle(bayt))
    {
    case CerceveAyirici::Olay::METIN:
        if (m_baglanti.enjektor != nullptr)
        {
            static_cast<void>(m_baglanti.enjektor->ekle(bayt)); // Sığmazsa komut "bilinmeyen" görünür.
        }
        break;
    case CerceveAyirici::Olay::PAKET:
        paketiAc(ayirici.paket());
        break;
    case CerceveAyirici::Olay::BOZUK:
        ++m_bozukCerceve;
        break;
    default:
        break;
    }
}

void HaberlesmeTask::paketiAc(const telemetri::SifreliPaket& paket) noexcept
{
    telemetri::Paket komut;
    if ((m_muhur.ac(paket, komut) != Sonuc::BASARILI) || !m_suzgec.kabulEt(komut))
    {
        ++m_reddedilenPaket;
        return;
    }
    komutuIsle(komut);
}

void HaberlesmeTask::komutuIsle(const telemetri::Paket& komut) noexcept
{
    const Sonuc sonuc = komutGecerliMi(komut) ? uygula(komut) : Sonuc::GECERSIZ_PARAMETRE;
    gonder(telemetri::PaketTuru::CEVAP, cevapYuku(komut, sonuc));
}

Sonuc HaberlesmeTask::uygula(const telemetri::Paket& komut) noexcept
{
    switch (komut.tur)
    {
    case telemetri::PaketTuru::DURUM_ISTE:
        durumGonder();
        return Sonuc::BASARILI;
    case telemetri::PaketTuru::MOD_SINIRLA:
        m_baglanti.guc.sinirla(static_cast<GucModu>(komut.yuk.veri()[0]));
        return Sonuc::BASARILI;
    case telemetri::PaketTuru::FAYDALI_YUKU_AC:
        m_baglanti.guc.faydaliYukuAc(komut.yuk.veri()[0] == 1U);
        return Sonuc::BASARILI;
    case telemetri::PaketTuru::GUNESE_AL:
        m_baglanti.guc.guneseAl(komut.yuk.veri()[0] == 1U);
        return Sonuc::BASARILI;
    case telemetri::PaketTuru::HATA_ENJEKTE_ET:
        return enjektoreVer(komut.yuk);
    default:
        return Sonuc::GECERSIZ_PARAMETRE;
    }
}

Sonuc HaberlesmeTask::enjektoreVer(const telemetri::Yuk& metin) noexcept
{
    if (m_baglanti.enjektor == nullptr)
    {
        return Sonuc::GECERSIZ_PARAMETRE;
    }
    Sonuc sonuc = Sonuc::BASARILI;
    for (uint32_t i = 0U; (i < metin.boyut()) && (sonuc == Sonuc::BASARILI); ++i)
    {
        sonuc = m_baglanti.enjektor->ekle(metin.veri()[i]);
    }
    // Yarım kalan komutun da satırı bitirilir; sonraki komuta yapışmasın.
    const Sonuc satirSonu = m_baglanti.enjektor->ekle(static_cast<uint8_t>('\n'));
    return (sonuc == Sonuc::BASARILI) ? satirSonu : sonuc;
}

void HaberlesmeTask::durumGonder() noexcept
{
    DurumBilgisi bilgi;
    bilgi.zamanMs = simdiMs();
    bilgi.guc = m_baglanti.guc.durum();
    bilgi.faydaliYukAcik = m_baglanti.guc.faydaliYukAcikMi();
    bilgi.atilanKayit = m_baglanti.kuyruk.atilanSayisi();
    bilgi.bozukCerceve = m_bozukCerceve;
    bilgi.reddedilenPaket = m_reddedilenPaket;
    gonder(telemetri::PaketTuru::DURUM, durumYuku(bilgi));
}

void HaberlesmeTask::olcumleriGonder() noexcept
{
    telemetri::TelemetriKaydi kayit;
    for (uint32_t i = 0U; (i < telemetri::TelemetriKuyrugu::BOY) && m_baglanti.kuyruk.al(kayit, 0U); ++i)
    {
        gonder(telemetri::PaketTuru::FAYDALI_YUK, faydaliYukYuku(kayit));
    }
}

void HaberlesmeTask::yiginGonder() noexcept
{
    rtos::YiginDurumu yigin;
    if (m_baglanti.yiginlar.siradaki(yigin) == Sonuc::BASARILI)
    {
        gonder(telemetri::PaketTuru::YIGIN, yiginYuku(simdiMs(), yigin));
    }
}

void HaberlesmeTask::yukKorumasiGonder() noexcept
{
    const YukKorumaDurumlari yukler = m_baglanti.guc.yukKorumasi();
    if (yukler != m_gonderilenYukler)
    {
        gonder(telemetri::PaketTuru::YUK_KORUMASI, yukKorumasiYuku(simdiMs(), yukler));
        m_gonderilenYukler = yukler;
    }
}

void HaberlesmeTask::gonder(telemetri::PaketTuru tur, const telemetri::Yuk& yuk) noexcept
{
    uint64_t sayac = 0U;
    telemetri::SifreliPaket paket;
    if (!kullanilabilirMi(m_baglanti.sayac.sonraki(sayac)) ||
        (m_muhur.muhurle({tur, sayac, yuk}, paket) != Sonuc::BASARILI))
    {
        return;
    }
    const telemetri::Cerceve cerceve = telemetri::cerceveYap(paket);
    // Gönderilemeyen paket yeniden denenmez: yer istasyonu kaybı sayaçtaki boşluktan görür.
    static_cast<void>(m_baglanti.uart.gonder(cerceve.veri(), cerceve.boyut()));
}

} // namespace kupuydu::alt_sistemler
