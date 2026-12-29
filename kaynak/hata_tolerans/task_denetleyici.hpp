/**
 * @file    task_denetleyici.hpp
 * @brief   Yazılım watchdog'u: susan görevi yeniden başlatır, sistem sağlıklıysa donanım watchdog'unu besler.
 *
 * @details Her görev düzenli olarak kalpAtisi() çağırır. Zaman aşımından uzun susan görev yeniden başlatılır.
 *          Görev üst üste MAKS_DENEME kez başlatıldığı halde yine susarsa sorun görev düzeyinde çözülemiyor
 *          demektir: donanım watchdog'u artık beslenmez ve tüm kart resetlenir (MIMARI §3, K-019).
 *
 *          Sınıf FreeRTOS'u ve saati bilmez; zaman parametreyle gelir. Bu yüzden kurtarma mantığının tamamı
 *          PC'de test edilir.
 *
 *          Yığınını taşıran (K-051) veya korunan belleğe yazmaya çalışan (K-052) görev, kalp atışı sürse de
 *          susmuş gibi kurtarılır.
 *
 *          Sınırlama: kalp atışı görevin döndüğünü gösterir, doğru hesap yaptığını göstermez. Yanlış sonucu
 *          görev TMR'ı yakalar.
 *
 * @gereksinim G-07
 * @bagimlilik driver/i_watchdog.hpp, rtos/i_task_baslatici.hpp, rtos/i_kalp_atisi.hpp,
 * hata_tolerans/tmr_degisken.hpp, ortak/sabit_buffer.hpp
 */
#pragma once

#include "driver/i_watchdog.hpp"
#include "hata_tolerans/tmr_degisken.hpp"
#include "ortak/sabit_buffer.hpp"
#include "ortak/sonuc.hpp"
#include "rtos/i_kalp_atisi.hpp"
#include "rtos/i_task_baslatici.hpp"

#include <array>
#include <atomic>
#include <cstdint>

namespace kupuydu::hata_tolerans
{

enum class KurtarmaNedeni : uint8_t
{
    SESSIZLIK = 0,
    YIGIN_TASMASI,
    BELLEK_IHLALI, // Görev, bellek koruma biriminin (MPU) kapattığı yere erişmek istedi.
};

// Bir görevin kurtarılması için yapılan işlemin kaydı. Log'a ve D5 ölçümüne gider.
struct KurtarmaOlayi
{
    uint32_t taskNo;
    uint32_t sessizlikMs; // Son kalp atışından algılamaya kadar geçen süre.
    uint32_t deneme;      // Üst üste kaçıncı yeniden başlatma.
    Sonuc sonuc;          // BASARILI: yeniden başlatıldı. Diğerleri: başlatılamadı.
    KurtarmaNedeni neden;
};

// kaydet() görevler başlamadan önce, kontrol() yalnızca denetleyici görevden çağrılır.
// kalpAtisi() ve kurtarmaIste() her yerden çağrılabilir.
class TaskDenetleyici final : public rtos::IKalpAtisiAlici
{
  public:
    static constexpr uint32_t MAKS_TASK = 12U; // Kartta 9 görev izlenir. Sığmayan görev açılışı durdurur.
    static constexpr uint32_t MAKS_DENEME = 3U;
    static constexpr uint32_t MAKS_ZAMAN_ASIMI_MS = 60'000U;

    // Yeniden başlatılan görev bu kadar zaman aşımı boyunca çalışırsa iyileşmiş sayılır ve deneme sayacı
    // silinir. İlk kalp atışında silinseydi, her açılışta bir kez atıp kilitlenen görev sonsuza dek
    // denenirdi.
    static constexpr uint32_t IYILESME_KATI = 10U;

    using Olaylar = SabitBuffer<KurtarmaOlayi, MAKS_TASK>;

    TaskDenetleyici(rtos::ITaskBaslatici& baslatici, driver::IWatchdog& watchdog) noexcept
        : m_baslatici(baslatici), m_watchdog(watchdog)
    {
    }

    TaskDenetleyici(const TaskDenetleyici&) = delete;
    TaskDenetleyici& operator=(const TaskDenetleyici&) = delete;

    // Görevi izlemeye alır ve numarasını taskNo'ya yazar. Süre simdiMs'ten itibaren sayılır.
    // Dönüş: BASARILI, DOLU veya zaman aşımı 1 ile MAKS_ZAMAN_ASIMI_MS arasında değilse GECERSIZ_PARAMETRE.
    [[nodiscard]] Sonuc kaydet(uint32_t zamanAsimiMs, uint32_t simdiMs, uint32_t& taskNo) noexcept;

    // Görevin yaşadığını bildirir. Geçersiz numara yok sayılır: bozulan bir numara başka görevi canlı
    // göstermemelidir.
    void kalpAtisi(uint32_t taskNo, uint32_t simdiMs) noexcept override;

    // Görevin kalp atışına bakılmadan kurtarılmasını ister. Görev bir sonraki kontrol()'de yeniden
    // başlatılır; başlatılamazsa istek silinmez ve watchdog beslenmez.
    void kurtarmaIste(uint32_t taskNo, KurtarmaNedeni neden) noexcept;

    // Tüm görevleri denetler, susanları yeniden başlatır ve herkes sağlıklıysa watchdog'u besler.
    // olaylar: bu denetimde yapılan kurtarmalar (önceki içeriği silinir).
    // Dönüş: BASARILI (susan yok), DUZELTILDI (susanlar yeniden başlatıldı),
    //        DUZELTILEMEDI (en az bir görev kurtarılamıyor, kart resetlenecek).
    [[nodiscard]] Sonuc kontrol(uint32_t simdiMs, Olaylar& olaylar) noexcept;

    [[nodiscard]] uint32_t taskSayisi() const noexcept { return m_taskSayisi; }

  private:
    struct Kayit
    {
        // atomic: görev yazarken denetleyici okur.
        std::atomic<uint32_t> sonAtisMs{0U};
        std::atomic<KurtarmaNedeni> istek{KurtarmaNedeni::SESSIZLIK}; // SESSIZLIK: istek yok.
        uint32_t zamanAsimiMs = 0U;
        uint32_t sonBaslatmaMs = 0U;
        TmrDegisken<uint32_t> deneme{0U};
    };

    [[nodiscard]] Sonuc taskKontrol(uint32_t taskNo, uint32_t simdiMs, Olaylar& olaylar) noexcept;
    [[nodiscard]] static uint32_t sessizlik(const Kayit& kayit, uint32_t simdiMs) noexcept;
    [[nodiscard]] static uint32_t denemeOku(Kayit& kayit) noexcept;

    rtos::ITaskBaslatici& m_baslatici;
    driver::IWatchdog& m_watchdog;
    std::array<Kayit, MAKS_TASK> m_kayitlar{};
    uint32_t m_taskSayisi = 0U;
};

} // namespace kupuydu::hata_tolerans
