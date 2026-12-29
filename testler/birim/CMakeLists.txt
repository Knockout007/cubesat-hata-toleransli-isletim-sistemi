#[[
  PC birim testleri (GoogleTest).
  GoogleTest ilk yapılandırmada internetten indirilir (FetchContent); repoya eklemeye gerek yok.
]]
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Yeni test dosyası ekleyince bu listeye yaz.
add_executable(birim_testler
    test_asiri_akim_korumasi.cpp
    test_bellek_tarayici.cpp
    test_bit_hatasi_ureteci.cpp
    test_bit_islemleri.cpp
    test_bmp180_driver.cpp
    test_cerceve_ayirici.cpp
    test_cobs.cpp
    test_crc16.cpp
    test_dogrula.cpp
    test_dogrula_ucus.cpp
    test_ecc_bellek.cpp
    test_enjeksiyon_komutu.cpp
    test_guc_modu.cpp
    test_guc_yonetimi.cpp
    test_guvenli_kanal.cpp
    test_hamming_secded.cpp
    test_hata_hedefi.cpp
    test_ina3221_driver.cpp
    test_istatistik.cpp
    test_kilit.cpp
    test_komut_suzgeci.cpp
    test_koruma.cpp
    test_korunan_bellek_kilidi.cpp
    test_latch_up_taklidi.cpp
    test_mbedtls.cpp
    test_mpu_bolgesi.cpp
    test_nonce_sayaci.cpp
    test_oylayici.cpp
    test_paket.cpp
    test_paket_muhru.cpp
    test_paylasilan_tmr.cpp
    test_reset_bayraklari.cpp
    test_reset_kaydi.cpp
    test_sabit_buffer.cpp
    test_satir_yazici.cpp
    test_sahte_donanim.cpp
    test_simulasyon.cpp
    test_sonuc.cpp
    test_task_denetleyici.cpp
    test_telemetri_paketleri.cpp
    test_tmr_degisken.cpp
    test_yer_komutu.cpp
)
target_link_libraries(birim_testler PRIVATE kupuydu_simulasyon GTest::gtest_main)

# Çekirdek, korumalar kapalı olarak bir kez daha derlenir. Aynı test dosyası iki programda da çalışır.
get_target_property(CEKIRDEK_KAYNAKLARI kupuydu_cekirdek SOURCES)
list(TRANSFORM CEKIRDEK_KAYNAKLARI PREPEND ${CMAKE_SOURCE_DIR}/)
add_executable(korumasiz_testler test_koruma.cpp ${CEKIRDEK_KAYNAKLARI})
target_include_directories(korumasiz_testler PRIVATE ${CMAKE_SOURCE_DIR}/kaynak)
target_compile_definitions(korumasiz_testler PRIVATE KUPUYDU_TMR_KAPALI KUPUYDU_ECC_KAPALI KUPUYDU_WATCHDOG_KAPALI)
target_link_libraries(korumasiz_testler PRIVATE kupuydu_ayarlar kupuydu_mbedtls GTest::gtest_main)
if(MINGW)
    target_link_options(korumasiz_testler PRIVATE -static)
endif()

include(GoogleTest)
# NIST vektörleri veri/ altından göreli yolla okunur.
gtest_discover_tests(birim_testler WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
gtest_discover_tests(korumasiz_testler TEST_PREFIX Korumasiz.)
