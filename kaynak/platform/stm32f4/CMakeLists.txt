#[[
  Kart programı (NUCLEO-F446RE).
  Donanım kodunu STM32CubeMX üretir: ayar dosyası stm32f4.ioc, çıktısı Core/, Drivers/ ve cmake/stm32cubemx/.
  Üretilen dosyalar elle değiştirilmez; yalnızca "USER CODE" blokları arasına yazılanlar yeniden üretimde korunur.
]]

# CubeMX'in ürettiği CMake dosyası kaynakları bu adı taşıyan hedefe ekler. Değişiklik yalnızca bu klasörde geçerlidir.
set(CMAKE_PROJECT_NAME kupuydu_ucus)

add_executable(kupuydu_ucus
    deneme_tasklari.cpp
    flash_driver.cpp
    i2c_driver.cpp
    mpu_driver.cpp
    reset_driver.cpp
    uart_driver.cpp
    uygulama.cpp
)
set_target_properties(kupuydu_ucus PROPERTIES SUFFIX ".elf" RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
if(KUPUYDU_OLCUM)
    target_sources(kupuydu_ucus PRIVATE olcum_task.cpp)
    target_compile_definitions(kupuydu_ucus PRIVATE KUPUYDU_OLCUM)
endif()
add_subdirectory(cmake/stm32cubemx)

# Anahtar koda yazılmaz: repo herkese açık. Yer istasyonunun da okuduğu dosyadan alınır, derleme klasörüne üretilen
# başlıkla programa girer (K-037). Aynı nedenle .elf dosyası da paylaşılmamalıdır.
set(KUPUYDU_ANAHTAR_DOSYASI ${CMAKE_SOURCE_DIR}/uydu.key CACHE FILEPATH "Uydu ile yer istasyonunun ortak anahtarı")
if(NOT EXISTS ${KUPUYDU_ANAHTAR_DOSYASI})
    message(FATAL_ERROR "Şifreleme anahtarı yok: ${KUPUYDU_ANAHTAR_DOSYASI}\n"
                        "Oluşturmak için proje kökünde: python -m araclar.yer_istasyonu.anahtar_uret")
endif()
file(STRINGS ${KUPUYDU_ANAHTAR_DOSYASI} ANAHTAR_METNI)
string(LENGTH "${ANAHTAR_METNI}" ANAHTAR_UZUNLUGU)
if(NOT ANAHTAR_UZUNLUGU EQUAL 32 OR NOT ANAHTAR_METNI MATCHES "^[0-9a-f]+$")
    message(FATAL_ERROR "${KUPUYDU_ANAHTAR_DOSYASI} içinde tek satırda 32 küçük onaltılık basamak olmalı")
endif()
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1, " KUPUYDU_ANAHTAR_BAYTLARI "${ANAHTAR_METNI}")
configure_file(anahtar_yerel.hpp.in ${CMAKE_CURRENT_BINARY_DIR}/uretilen/anahtar_yerel.hpp @ONLY)
# Dosya değişince sonraki derleme yeni anahtarı alır.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${KUPUYDU_ANAHTAR_DOSYASI})
target_include_directories(kupuydu_ucus PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/uretilen)

# Anahtar sözcüksüz biçim zorunlu: üretilen dosya da böyle bağlıyor, CMake ikisinin karışmasına izin vermez.
target_link_libraries(kupuydu_ucus stm32cubemx kupuydu_rtos)

# -fno-use-linker-plugin: linker, araçların yolu Türkçe harf içeriyorsa LTO eklentisini yükleyemeyip durur. LTO
# kullanmadığımız için eklentiye gerek yok.
target_link_options(kupuydu_ucus PRIVATE
    -fno-use-linker-plugin
    -T${CMAKE_CURRENT_SOURCE_DIR}/STM32F446xx_FLASH.ld
    -Wl,-Map=${CMAKE_BINARY_DIR}/kupuydu_ucus.map
)

# Karta yükleme: cmake --build --preset stm32 --target yukle
# reset=HWrst: kart reset hattından resetlenir. Varsayılan yazılım reseti hata sayılır, art arda üç yükleme kartı
# güvenli moda sokardı.
# Dosya göreli yolla verilir: yükleyici, Türkçe harf içeren tam yolu reddediyor.
file(GLOB YUKLEYICI_KLASORLERI "$ENV{LOCALAPPDATA}/stm32cube/bundles/programmer/*/bin")
find_program(STM32_YUKLEYICI STM32_Programmer_CLI PATHS ${YUKLEYICI_KLASORLERI} NO_CMAKE_FIND_ROOT_PATH)
if(STM32_YUKLEYICI)
    add_custom_target(yukle
        COMMAND ${STM32_YUKLEYICI} --connect port=SWD reset=HWrst --write $<TARGET_FILE_NAME:kupuydu_ucus> --verify --start
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        DEPENDS kupuydu_ucus
        COMMENT "Program karta yükleniyor"
        VERBATIM
    )
endif()
