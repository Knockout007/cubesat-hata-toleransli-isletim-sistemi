/**
 * @file    test_task_denetleyici.cpp
 * @brief   hata_tolerans/task_denetleyici.hpp için birim testleri.
 */
#include "hata_tolerans/task_denetleyici.hpp"

#include <gtest/gtest.h>

#include <vector>

using kupuydu::Sonuc;
using kupuydu::hata_tolerans::KurtarmaNedeni;
using kupuydu::hata_tolerans::KurtarmaOlayi;
using kupuydu::hata_tolerans::TaskDenetleyici;

namespace
{

class SahteBaslatici final : public kupuydu::rtos::ITaskBaslatici
{
  public:
    Sonuc yenidenBaslat(uint32_t taskNo) noexcept override
    {
        baslatilanlar.push_back(taskNo);
        return donecek;
    }

    std::vector<uint32_t> baslatilanlar;
    Sonuc donecek = Sonuc::BASARILI;
};

class SahteWatchdog final : public kupuydu::driver::IWatchdog
{
  public:
    void besle() noexcept override { ++beslemeSayisi; }

    uint32_t beslemeSayisi = 0U;
};

} // namespace

class TaskDenetleyiciTesti : public ::testing::Test
{
  protected:
    static constexpr uint32_t ZAMAN_ASIMI_MS = 500U;
    static constexpr uint32_t PERIYOT_MS = 100U;

    uint32_t taskEkle(uint32_t simdiMs = 0U)
    {
        uint32_t taskNo = 0U;
        EXPECT_EQ(m_denetleyici.kaydet(ZAMAN_ASIMI_MS, simdiMs, taskNo), Sonuc::BASARILI);
        return taskNo;
    }

    Sonuc kontrol(uint32_t simdiMs) { return m_denetleyici.kontrol(simdiMs, m_olaylar); }

    KurtarmaOlayi olay(uint32_t sira) const
    {
        KurtarmaOlayi okunan{};
        EXPECT_EQ(m_olaylar.oku(sira, okunan), Sonuc::BASARILI);
        return okunan;
    }

    SahteBaslatici m_baslatici;
    SahteWatchdog m_watchdog;
    TaskDenetleyici m_denetleyici{m_baslatici, m_watchdog};
    TaskDenetleyici::Olaylar m_olaylar;
};

TEST_F(TaskDenetleyiciTesti, SaglikliSistemdeWatchdogBeslenir)
{
    const uint32_t taskNo = taskEkle();
    for (uint32_t simdi = PERIYOT_MS; simdi <= 5000U; simdi += PERIYOT_MS)
    {
        m_denetleyici.kalpAtisi(taskNo, simdi);
        ASSERT_EQ(kontrol(simdi), Sonuc::BASARILI);
    }
    EXPECT_EQ(m_watchdog.beslemeSayisi, 50U);
    EXPECT_TRUE(m_baslatici.baslatilanlar.empty());
}

TEST_F(TaskDenetleyiciTesti, YalnizcaSusanTaskYenidenBaslatilir)
{
    const uint32_t saglikli = taskEkle();
    const uint32_t susan = taskEkle();
    m_denetleyici.kalpAtisi(saglikli, 600U);

    EXPECT_EQ(kontrol(600U), Sonuc::DUZELTILDI);

    EXPECT_EQ(m_baslatici.baslatilanlar, std::vector<uint32_t>{susan});
    ASSERT_EQ(m_olaylar.boyut(), 1U);
    EXPECT_EQ(olay(0U).taskNo, susan);
    EXPECT_EQ(olay(0U).sessizlikMs, 600U);
    EXPECT_EQ(olay(0U).deneme, 1U);
    EXPECT_EQ(olay(0U).sonuc, Sonuc::BASARILI);
}

// D5 başarı ölçütü: algılama süresi, zaman aşımı artı bir denetim periyodunu geçmemeli.
TEST_F(TaskDenetleyiciTesti, AlgilamaSuresiZamanAsimiArtiBirPeriyoduGecmez)
{
    for (uint32_t sonAtis = 0U; sonAtis < PERIYOT_MS; ++sonAtis)
    {
        SahteBaslatici baslatici;
        TaskDenetleyici denetleyici(baslatici, m_watchdog);
        uint32_t taskNo = 0U;
        ASSERT_EQ(denetleyici.kaydet(ZAMAN_ASIMI_MS, sonAtis, taskNo), Sonuc::BASARILI);

        uint32_t simdi = PERIYOT_MS;
        while (denetleyici.kontrol(simdi, m_olaylar) == Sonuc::BASARILI)
        {
            simdi += PERIYOT_MS;
            ASSERT_LT(simdi, 10'000U);
        }
        EXPECT_GT(olay(0U).sessizlikMs, ZAMAN_ASIMI_MS);
        EXPECT_LE(olay(0U).sessizlikMs, ZAMAN_ASIMI_MS + PERIYOT_MS);
    }
}

TEST_F(TaskDenetleyiciTesti, KurtarmaDenetimindeWatchdogBeslenmezSonrakindeBeslenir)
{
    taskEkle();
    ASSERT_EQ(kontrol(600U), Sonuc::DUZELTILDI);
    EXPECT_EQ(m_watchdog.beslemeSayisi, 0U);

    ASSERT_EQ(kontrol(700U), Sonuc::BASARILI);
    EXPECT_EQ(m_watchdog.beslemeSayisi, 1U);
}

TEST_F(TaskDenetleyiciTesti, HakkiBitenTaskSistemiDonanimWatchdogunaBirakir)
{
    taskEkle();
    uint32_t simdi = 0U;
    for (uint32_t deneme = 1U; deneme <= TaskDenetleyici::MAKS_DENEME; ++deneme)
    {
        simdi += ZAMAN_ASIMI_MS + 1U;
        ASSERT_EQ(kontrol(simdi), Sonuc::DUZELTILDI);
        ASSERT_EQ(olay(0U).deneme, deneme);
    }

    for (uint32_t i = 0U; i < 5U; ++i)
    {
        simdi += ZAMAN_ASIMI_MS + 1U;
        EXPECT_EQ(kontrol(simdi), Sonuc::DUZELTILEMEDI);
    }
    EXPECT_EQ(m_baslatici.baslatilanlar.size(), TaskDenetleyici::MAKS_DENEME);
    EXPECT_EQ(m_watchdog.beslemeSayisi, 0U);
}

// Her açılışta bir kez atıp kilitlenen görev de sonunda donanım watchdog'una bırakılmalı.
TEST_F(TaskDenetleyiciTesti, BirKezAtipKilitlenenTaskSonsuzaDekDenenmez)
{
    const uint32_t taskNo = taskEkle();
    uint32_t simdi = 0U;
    Sonuc sonuc = Sonuc::BASARILI;
    while ((sonuc != Sonuc::DUZELTILEMEDI) && (simdi < 60'000U))
    {
        simdi += PERIYOT_MS;
        sonuc = kontrol(simdi);
        if (sonuc == Sonuc::DUZELTILDI)
        {
            m_denetleyici.kalpAtisi(taskNo, simdi + 1U);
        }
    }
    EXPECT_EQ(sonuc, Sonuc::DUZELTILEMEDI);
    EXPECT_EQ(m_baslatici.baslatilanlar.size(), TaskDenetleyici::MAKS_DENEME);
}

TEST_F(TaskDenetleyiciTesti, IyilesenTaskHaklariniGeriKazanir)
{
    const uint32_t taskNo = taskEkle();
    uint32_t simdi = 0U;
    for (uint32_t tur = 0U; tur < 10U; ++tur)
    {
        simdi += ZAMAN_ASIMI_MS + 1U;
        ASSERT_EQ(kontrol(simdi), Sonuc::DUZELTILDI);
        ASSERT_EQ(olay(0U).deneme, 1U);

        const uint32_t iyilesme = simdi + ZAMAN_ASIMI_MS * TaskDenetleyici::IYILESME_KATI + PERIYOT_MS;
        while (simdi < iyilesme)
        {
            simdi += PERIYOT_MS;
            m_denetleyici.kalpAtisi(taskNo, simdi);
            ASSERT_EQ(kontrol(simdi), Sonuc::BASARILI);
        }
    }
}

TEST_F(TaskDenetleyiciTesti, BaslatilamayanTaskWatchdogBeslemesiniKeser)
{
    taskEkle();
    m_baslatici.donecek = Sonuc::DONANIM_HATASI;

    EXPECT_EQ(kontrol(600U), Sonuc::DUZELTILEMEDI);
    EXPECT_EQ(olay(0U).sonuc, Sonuc::DONANIM_HATASI);
    EXPECT_EQ(m_watchdog.beslemeSayisi, 0U);
}

TEST_F(TaskDenetleyiciTesti, AyniAndaSusanTasklarinHepsiKaydedilir)
{
    for (uint32_t i = 0U; i < TaskDenetleyici::MAKS_TASK; ++i)
    {
        taskEkle();
    }
    EXPECT_EQ(kontrol(600U), Sonuc::DUZELTILDI);
    EXPECT_EQ(m_olaylar.boyut(), TaskDenetleyici::MAKS_TASK);
}

// Milisaniye sayacı yaklaşık 50 günde bir başa döner.
TEST_F(TaskDenetleyiciTesti, SaatBasaDonunceYanlisAlarmVermez)
{
    constexpr uint32_t BASLANGIC = 0xFFFFFF00U;
    const uint32_t taskNo = taskEkle(BASLANGIC);
    for (uint32_t gecen = PERIYOT_MS; gecen <= 2000U; gecen += PERIYOT_MS)
    {
        m_denetleyici.kalpAtisi(taskNo, BASLANGIC + gecen);
        ASSERT_EQ(kontrol(BASLANGIC + gecen), Sonuc::BASARILI);
    }
    EXPECT_EQ(kontrol(BASLANGIC + 2000U + ZAMAN_ASIMI_MS + 1U), Sonuc::DUZELTILDI);
}

TEST_F(TaskDenetleyiciTesti, SaatOkunduktanSonraGelenAtisSaglikliSayilir)
{
    const uint32_t taskNo = taskEkle(1000U);
    m_denetleyici.kalpAtisi(taskNo, 1001U);
    EXPECT_EQ(kontrol(1000U), Sonuc::BASARILI);
}

// Bit hatası son atış zamanını uzak geleceğe taşırsa görev sonsuza dek canlı görünmemeli.
TEST_F(TaskDenetleyiciTesti, UzakGelecektekiAtisSusmaSayilir)
{
    const uint32_t taskNo = taskEkle(1000U);
    m_denetleyici.kalpAtisi(taskNo, 1000U + (1U << 30U));
    EXPECT_EQ(kontrol(1100U), Sonuc::DUZELTILDI);
}

TEST_F(TaskDenetleyiciTesti, GecersizKayitVeAtisReddedilir)
{
    uint32_t taskNo = 99U;
    EXPECT_EQ(m_denetleyici.kaydet(0U, 0U, taskNo), Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_EQ(m_denetleyici.kaydet(TaskDenetleyici::MAKS_ZAMAN_ASIMI_MS + 1U, 0U, taskNo),
              Sonuc::GECERSIZ_PARAMETRE);
    EXPECT_EQ(taskNo, 99U);

    for (uint32_t i = 0U; i < TaskDenetleyici::MAKS_TASK; ++i)
    {
        taskEkle();
    }
    EXPECT_EQ(m_denetleyici.kaydet(ZAMAN_ASIMI_MS, 0U, taskNo), Sonuc::DOLU);
    EXPECT_EQ(m_denetleyici.taskSayisi(), TaskDenetleyici::MAKS_TASK);

    m_denetleyici.kalpAtisi(TaskDenetleyici::MAKS_TASK, 600U);
    EXPECT_EQ(kontrol(600U), Sonuc::DUZELTILDI); // Geçersiz atış kimseyi canlı göstermedi.
    EXPECT_EQ(m_olaylar.boyut(), TaskDenetleyici::MAKS_TASK);
}

TEST_F(TaskDenetleyiciTesti, YiginiTasanTaskAtisiSurerkenDeBaslatilir)
{
    const uint32_t saglikli = taskEkle();
    const uint32_t tasan = taskEkle();
    m_denetleyici.kalpAtisi(saglikli, 100U);
    m_denetleyici.kalpAtisi(tasan, 100U);
    m_denetleyici.kurtarmaIste(tasan, KurtarmaNedeni::YIGIN_TASMASI);

    EXPECT_EQ(kontrol(100U), Sonuc::DUZELTILDI);
    EXPECT_EQ(m_baslatici.baslatilanlar, std::vector<uint32_t>{tasan});
    EXPECT_EQ(olay(0U).neden, KurtarmaNedeni::YIGIN_TASMASI);
    EXPECT_EQ(m_watchdog.beslemeSayisi, 0U);

    EXPECT_EQ(kontrol(200U), Sonuc::BASARILI); // Bildirim bir kez işlenir.
    EXPECT_EQ(m_watchdog.beslemeSayisi, 1U);
}

TEST_F(TaskDenetleyiciTesti, SusanTaskTasmaSayilmaz)
{
    taskEkle();
    ASSERT_EQ(kontrol(600U), Sonuc::DUZELTILDI);
    EXPECT_EQ(olay(0U).neden, KurtarmaNedeni::SESSIZLIK);
}

// Bildirim silinseydi sonraki denetim görevi sağlıklı sayar ve bozuk bellekle çalışan kart beslenirdi.
TEST_F(TaskDenetleyiciTesti, HakkiBitenTasmadaWatchdogBirDahaBeslenmez)
{
    const uint32_t taskNo = taskEkle();
    for (uint32_t deneme = 1U; deneme <= TaskDenetleyici::MAKS_DENEME; ++deneme)
    {
        m_denetleyici.kurtarmaIste(taskNo, KurtarmaNedeni::YIGIN_TASMASI);
        ASSERT_EQ(kontrol(deneme), Sonuc::DUZELTILDI);
    }
    m_denetleyici.kurtarmaIste(taskNo, KurtarmaNedeni::YIGIN_TASMASI);
    for (uint32_t simdi = 10U; simdi < 15U; ++simdi)
    {
        m_denetleyici.kalpAtisi(taskNo, simdi);
        EXPECT_EQ(kontrol(simdi), Sonuc::DUZELTILEMEDI);
    }
    EXPECT_EQ(m_watchdog.beslemeSayisi, 0U);
}

TEST_F(TaskDenetleyiciTesti, GecersizTasmaBildirimiYokSayilir)
{
    taskEkle();
    m_denetleyici.kurtarmaIste(TaskDenetleyici::MAKS_TASK, KurtarmaNedeni::YIGIN_TASMASI);
    EXPECT_EQ(kontrol(100U), Sonuc::BASARILI);
}
