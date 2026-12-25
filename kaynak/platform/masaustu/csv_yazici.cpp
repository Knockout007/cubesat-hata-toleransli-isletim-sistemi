/**
 * @file    csv_yazici.cpp
 * @brief   CsvYazici sınıfının gerçeklemesi.
 *
 * @bagimlilik platform/masaustu/csv_yazici.hpp
 */
#include "platform/masaustu/csv_yazici.hpp"

#include <array>
#include <cstdio>
#include <ctime>

namespace kupuydu::masaustu
{

namespace
{

std::string komutCiktisi(const char* komut)
{
#if defined(_WIN32)
    std::FILE* boru = _popen(komut, "r");
#else
    std::FILE* boru = popen(komut, "r");
#endif
    if (boru == nullptr)
    {
        return {};
    }

    std::string cikti;
    std::array<char, 256> parca{};
    while (std::fgets(parca.data(), static_cast<int>(parca.size()), boru) != nullptr)
    {
        cikti += parca.data();
    }

#if defined(_WIN32)
    _pclose(boru);
#else
    pclose(boru);
#endif
    return cikti;
}

std::string simdikiTarih()
{
    const std::time_t simdi = std::time(nullptr);
    std::array<char, 32> metin{};
    std::strftime(metin.data(), metin.size(), "%Y-%m-%dT%H:%M:%S", std::localtime(&simdi));
    return metin.data();
}

} // namespace

std::string gitCommit()
{
    std::string kimlik = komutCiktisi("git rev-parse --short HEAD");
    while (!kimlik.empty() && ((kimlik.back() == '\n') || (kimlik.back() == '\r')))
    {
        kimlik.pop_back();
    }
    if (kimlik.empty())
    {
        return "bilinmiyor";
    }

    // Yalnızca sonucu etkileyen dosyalara bakılır; yeni yazılan CSV'ler ölçümü "dirty" yapmamalı.
    const bool degisiklikVar =
        !komutCiktisi("git status --porcelain -- kaynak CMakeLists.txt CMakePresets.json").empty();
    return degisiklikVar ? kimlik + "-dirty" : kimlik;
}

Sonuc CsvYazici::ac(const std::string& yol, const DeneyBilgisi& bilgi)
{
    // binary: Windows'ta satır sonları CRLF'e çevrilmesin, dosya her sistemde aynı olsun.
    m_dosya.open(yol, std::ios::out | std::ios::trunc | std::ios::binary);
    if (!m_dosya.is_open())
    {
        return Sonuc::DONANIM_HATASI;
    }
    m_dosya << "# deney: " << bilgi.kod << '\n'
            << "# aciklama: " << bilgi.aciklama << '\n'
            << "# tarih: " << simdikiTarih() << '\n'
            << "# commit: " << gitCommit() << '\n'
            << "# seed: " << bilgi.seed << '\n'
            << "# yapilandirma: " << bilgi.yapilandirma << '\n'
            << bilgi.sutunlar << '\n';
    return Sonuc::BASARILI;
}

void CsvYazici::satir(const std::string& icerik)
{
    m_dosya << icerik << '\n';
}

Sonuc CsvYazici::kapat()
{
    m_dosya.close();
    return m_dosya.good() ? Sonuc::BASARILI : Sonuc::DONANIM_HATASI;
}

} // namespace kupuydu::masaustu
