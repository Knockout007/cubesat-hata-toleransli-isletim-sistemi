#[[
  Kök derleme dosyası.
  İki hedef var: masaüstü (PC testleri ve simülatör) ve kart (stm32). Hangisinin derleneceğini ön ayar seçer.
  Neden tek CMake? Aynı kaynak kodu hem PC'de test etmek hem karta yüklemek için iki ayrı proje tutmayalım.
]]
cmake_minimum_required(VERSION 3.25)
project(cubesat_hata_toleransli_isletim_sistemi VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # VS Code IntelliSense için

option(KUPUYDU_TESTLER "PC birim testlerini derle" ON)
option(KUPUYDU_SIMULATOR "PC deney simülatörünü (D1, D2, D3) derle" ON)
option(KUPUYDU_KART "Kart programını (NUCLEO-F446RE) derle" OFF)
option(KUPUYDU_HATA_ENJEKSIYONU "Deney için komutla hata üretmeyi aç (uçuş derlemesinde OFF)" ON)
option(KUPUYDU_OLCUM "İşlem sürelerini ve işlemci yükünü ölçen görev (D6)" OFF)
# Yalnızca D6 ve D9 karşılaştırması için kapatılır (K-041).
option(KUPUYDU_KORUMA_TMR "Üç kopya ve oylama" ON)
option(KUPUYDU_KORUMA_ECC "ECC ve bellek taraması" ON)
option(KUPUYDU_KORUMA_WATCHDOG "Susan görevi yeniden başlatan yazılım watchdog'u" ON)

# Projenin uyarı kuralları (KOD_STANDART §1). Tüm hedefler buna bağlanır.
add_library(kupuydu_ayarlar INTERFACE)
target_compile_options(kupuydu_ayarlar INTERFACE -Wall -Wextra -Wpedantic -Werror)

# Uçuş kodunun dil kısıtları. PRIVATE bağlanır: GoogleTest exception ve RTTI ister, kısıt testlere geçmemeli.
add_library(kupuydu_ucus_kisitlari INTERFACE)
target_compile_options(kupuydu_ucus_kisitlari INTERFACE -fno-exceptions -fno-rtti)

# mbedTLS'in kendi CMake dosyası kullanılmaz: TLS ve sertifika bölümlerini de derler. Bize yalnızca AES-GCM gerekiyor (K-034).
set(MBEDTLS_KLASORU ${CMAKE_CURRENT_SOURCE_DIR}/ucuncu_parti/mbedtls)
if(NOT EXISTS ${MBEDTLS_KLASORU}/library/gcm.c)
    message(FATAL_ERROR "mbedTLS eksik. Önce şunu çalıştır: git submodule update --init")
endif()
add_library(kupuydu_mbedtls STATIC
    ${MBEDTLS_KLASORU}/library/aes.c
    ${MBEDTLS_KLASORU}/library/block_cipher.c
    ${MBEDTLS_KLASORU}/library/constant_time.c
    ${MBEDTLS_KLASORU}/library/gcm.c
    ${MBEDTLS_KLASORU}/library/platform_util.c
)
if(WIN32)
    target_sources(kupuydu_mbedtls PRIVATE ${MBEDTLS_KLASORU}/library/platform.c)
endif()
# SYSTEM: üçüncü parti başlıklar projenin uyarı kurallarına takılmasın.
target_include_directories(kupuydu_mbedtls SYSTEM PUBLIC ${MBEDTLS_KLASORU}/include)
target_include_directories(kupuydu_mbedtls PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/kaynak)
# PUBLIC: ayarlar veri yapılarının boyunu değiştirir, kütüphaneyi kullanan kod da aynı ayarları görmelidir.
target_compile_definitions(kupuydu_mbedtls PUBLIC MBEDTLS_CONFIG_FILE="guvenlik/mbedtls_ayarlari.h")

# Donanımdan bağımsız çekirdek. Yeni .cpp dosyası ekleyince bu listeye yaz.
add_library(kupuydu_cekirdek STATIC
    kaynak/alt_sistemler/guc/asiri_akim_korumasi.cpp
    kaynak/alt_sistemler/guc/batarya_modeli.cpp
    kaynak/alt_sistemler/guc/guc_modu.cpp
    kaynak/alt_sistemler/guc/guc_yonetimi.cpp
    kaynak/alt_sistemler/haberlesme/cerceve_ayirici.cpp
    kaynak/alt_sistemler/haberlesme/telemetri_paketleri.cpp
    kaynak/alt_sistemler/haberlesme/yer_komutu.cpp
    kaynak/driver/bmp180_driver.cpp
    kaynak/driver/ina3221_driver.cpp
    kaynak/enjeksiyon/bit_hatasi_ureteci.cpp
    kaynak/enjeksiyon/ecc_hakemi.cpp
    kaynak/enjeksiyon/enjeksiyon_komutu.cpp
    kaynak/enjeksiyon/hata_hedefi.cpp
    kaynak/enjeksiyon/latch_up_taklidi.cpp
    kaynak/guvenlik/donem_defteri.cpp
    kaynak/guvenlik/guvenli_kanal.cpp
    kaynak/guvenlik/komut_suzgeci.cpp
    kaynak/guvenlik/nonce_sayaci.cpp
    kaynak/guvenlik/paket_muhru.cpp
    kaynak/hata_tolerans/bellek_tarayici.cpp
    kaynak/hata_tolerans/ecc_bellek.cpp
    kaynak/hata_tolerans/hamming_secded.cpp
    kaynak/hata_tolerans/reset_kaydi.cpp
    kaynak/hata_tolerans/task_denetleyici.cpp
    kaynak/ortak/crc16.cpp
    kaynak/ortak/dogrula.cpp
    kaynak/telemetri/cobs.cpp
    kaynak/telemetri/paket.cpp
)
target_include_directories(kupuydu_cekirdek PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/kaynak)
target_link_libraries(kupuydu_cekirdek PUBLIC kupuydu_ayarlar kupuydu_mbedtls PRIVATE kupuydu_ucus_kisitlari)
# PUBLIC: şablon sınıflar kullanan kodla derlenir, bütün program aynı ayarı görmelidir.
foreach(KORUMA TMR ECC WATCHDOG)
    if(NOT KUPUYDU_KORUMA_${KORUMA})
        target_compile_definitions(kupuydu_cekirdek PUBLIC KUPUYDU_${KORUMA}_KAPALI)
    endif()
endforeach()

# Yalnızca PC'de çalışan deneyler. Testler de bu kütüphaneyi kullandığı için programdan ayrı tutulur.
if(KUPUYDU_SIMULATOR OR KUPUYDU_TESTLER)
    add_library(kupuydu_simulasyon STATIC
        kaynak/platform/masaustu/csv_yazici.cpp
        kaynak/platform/masaustu/deney_d1.cpp
        kaynak/platform/masaustu/deney_d2.cpp
        kaynak/platform/masaustu/deney_d3.cpp
        kaynak/platform/masaustu/rastgele_uretec.cpp
    )
    # Kısıt burada da geçerli: yalnızca başlıktan oluşan uçuş sınıfları (ör. TmrDegisken) bu kodla derlenir.
    target_link_libraries(kupuydu_simulasyon PUBLIC kupuydu_cekirdek PRIVATE kupuydu_ucus_kisitlari)
    # Windows, C++ çalışma zamanını (libstdc++) PATH'te ilk bulduğu yerden yükler. Git Bash'te bu, Git'in eski
    # kopyasıdır ve program çöker. Kütüphane programın içine gömülünce PATH'in önemi kalmaz.
    if(MINGW)
        target_link_options(kupuydu_simulasyon INTERFACE -static)
    endif()
endif()

if(KUPUYDU_SIMULATOR)
    add_executable(kupuydu_simulator kaynak/platform/masaustu/simulator.cpp)
    target_link_libraries(kupuydu_simulator PRIVATE kupuydu_simulasyon)
endif()

# FreeRTOS iki yerde çalışır: kartta gerçek donanımla, PC'de FreeRTOS'un Windows uyarlamasıyla (testler/rtos).
# Ayarlar farklı FreeRTOSConfig.h dosyalarından gelir. FREERTOS_HEAP bilerek verilmez: dinamik bellek yönetimi
# derlemeye hiç girmez (K-010).
if(KUPUYDU_KART OR (KUPUYDU_TESTLER AND MINGW))
    if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/ucuncu_parti/FreeRTOS-Kernel/CMakeLists.txt)
        message(FATAL_ERROR "FreeRTOS eksik. Önce şunu çalıştır: git submodule update --init")
    endif()
    add_library(freertos_config INTERFACE)
    if(KUPUYDU_KART)
        set(FREERTOS_PORT GCC_ARM_CM4F CACHE STRING "" FORCE)
        target_include_directories(freertos_config SYSTEM INTERFACE kaynak/platform/stm32f4)
    else()
        set(FREERTOS_PORT MSVC_MINGW CACHE STRING "" FORCE)
        target_include_directories(freertos_config SYSTEM INTERFACE testler/rtos)
    endif()
    add_subdirectory(ucuncu_parti/FreeRTOS-Kernel ${CMAKE_BINARY_DIR}/freertos EXCLUDE_FROM_ALL SYSTEM)

    # FreeRTOS'a bağlı, ama donanımdan bağımsız kod.
    add_library(kupuydu_rtos STATIC
        kaynak/alt_sistemler/faydali_yuk/faydali_yuk_task.cpp
        kaynak/alt_sistemler/guc/guc_oylayici_task.cpp
        kaynak/alt_sistemler/guc/guc_task.cpp
        kaynak/alt_sistemler/guc/karar_kanali.cpp
        kaynak/alt_sistemler/haberlesme/haberlesme_task.cpp
        kaynak/enjeksiyon/hakem_task.cpp
        kaynak/enjeksiyon/hata_enjektoru_task.cpp
        kaynak/enjeksiyon/hata_noktasi.cpp
        kaynak/hata_tolerans/bellek_tarama_task.cpp
        kaynak/hata_tolerans/denetleyici_task.cpp
        kaynak/rtos/kaynak_sahipligi.cpp
        kaynak/rtos/log_task.cpp
        kaynak/rtos/paylasilan_i2c.cpp
        kaynak/rtos/paylasilan_uart.cpp
        kaynak/rtos/task.cpp
        kaynak/rtos/yigin_izleyici.cpp
        kaynak/telemetri/telemetri_kuyrugu.cpp
    )
    target_link_libraries(kupuydu_rtos PUBLIC kupuydu_cekirdek freertos_kernel PRIVATE kupuydu_ucus_kisitlari)
    if(KUPUYDU_HATA_ENJEKSIYONU)
        target_compile_definitions(kupuydu_rtos PUBLIC KUPUYDU_HATA_ENJEKSIYONU)
    endif()
endif()

if(KUPUYDU_KART)
    enable_language(ASM) # Başlangıç kodu (startup) assembly ile yazılı.
    add_subdirectory(kaynak/platform/stm32f4)
endif()

if(KUPUYDU_TESTLER)
    enable_testing()
    add_subdirectory(testler/birim)
    if(MINGW)
        add_subdirectory(testler/rtos)
    endif()
endif()
