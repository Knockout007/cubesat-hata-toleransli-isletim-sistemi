/**
 * @file    csv_yazici.hpp
 * @brief   Deney sonuçlarını meta veri başlığıyla CSV dosyasına yazan sınıf.
 *
 * @details Başlıktaki '#' satırları deneyi yeniden üretmek için gerekenleri taşır: tarih, git commit'i,
 *          seed ve yapılandırma (DEGERLENDIRME §5).
 *
 * @bagimlilik ortak/sonuc.hpp
 */
#pragma once

#include "ortak/sonuc.hpp"

#include <cstdint>
#include <fstream>
#include <string>

namespace kupuydu::masaustu
{

struct DeneyBilgisi
{
    std::string kod;          // "D1"
    std::string aciklama;     // Tek satırlık özet.
    std::string yapilandirma; // "ad=deger; ad=deger"
    std::string sutunlar;     // Virgülle ayrılmış sütun adları.
    uint64_t seed;
};

class CsvYazici
{
  public:
    // Dosyayı açar ve başlığı yazar. Var olan dosyanın üstüne yazar: aynı deneyin eski hali git
    // geçmişindedir. Dönüş: BASARILI veya dosya açılamadıysa DONANIM_HATASI.
    [[nodiscard]] Sonuc ac(const std::string& yol, const DeneyBilgisi& bilgi);

    void satir(const std::string& icerik);

    // Dosyayı kapatır. Dönüş: BASARILI veya yazılanların tamamı diske ulaşmadıysa DONANIM_HATASI.
    [[nodiscard]] Sonuc kapat();

  private:
    std::ofstream m_dosya;
};

// Çalışılan kodun kısa commit kimliği. Kaynak kodda commit edilmemiş değişiklik varsa sonuna "-dirty"
// eklenir: böyle bir ölçüm, git'teki hiçbir koddan birebir üretilemez.
[[nodiscard]] std::string gitCommit();

} // namespace kupuydu::masaustu
