/**
 * @file    kilit.hpp
 * @brief   Paylaşılan veriyi koruyan kilidin arayüzü ve kilidi otomatik bırakan yardımcı sınıf.
 *
 * @details Hata tolerans sınıfları FreeRTOS'u bilmez, yalnızca bu arayüzü bilir. Kartta kilit, kesmeleri kısa
 *          süre durduran kritik bölgedir; PC testlerinde sahtesi takılır.
 *          Mutex değil kritik bölge seçilmesinin nedeni K-018'de.
 *
 * @bagimlilik yok
 */
#pragma once

namespace kupuydu
{

class IKilit
{
  public:
    virtual void kilitle() noexcept = 0;
    virtual void birak() noexcept = 0;

  protected:
    ~IKilit() = default; // Nesneler statiktir, arayüz üzerinden silinmez.
};

// Tek görevli kod için: hiçbir şey yapmaz. Kilidin bilerek kullanılmadığını okuyana gösterir.
class KilitYok final : public IKilit
{
  public:
    void kilitle() noexcept override {}
    void birak() noexcept override {}
};

// Oluşturulunca kilitler, kapsamdan çıkınca bırakır (C#'taki lock bloğunun karşılığı).
// Böylece erken return eden bir kod kilidi açık unutamaz.
class KilitKoruyucu
{
  public:
    explicit KilitKoruyucu(IKilit& kilit) noexcept : m_kilit(kilit) { m_kilit.kilitle(); }
    ~KilitKoruyucu() { m_kilit.birak(); }

    KilitKoruyucu(const KilitKoruyucu&) = delete;
    KilitKoruyucu& operator=(const KilitKoruyucu&) = delete;

  private:
    IKilit& m_kilit;
};

} // namespace kupuydu
