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
    reset_driver.cpp
    uart_driver.cpp
    uygulama.cpp
)
set_target_properties(kupuydu_ucus PROPERTIES SUFFIX ".elf" RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
add_subdirectory(cmake/stm32cubemx)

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
