#[[
  Kart programı (NUCLEO-F446RE).
  Donanım kodunu STM32CubeMX üretir: ayar dosyası stm32f4.ioc, çıktısı Core/, Drivers/ ve cmake/stm32cubemx/.
  Üretilen dosyalar elle değiştirilmez; yalnızca "USER CODE" blokları arasına yazılanlar yeniden üretimde korunur.
]]

# CubeMX'in ürettiği CMake dosyası kaynakları bu adı taşıyan hedefe ekler. Değişiklik yalnızca bu klasörde geçerlidir.
set(CMAKE_PROJECT_NAME kupuydu_ucus)

add_executable(kupuydu_ucus)
set_target_properties(kupuydu_ucus PROPERTIES SUFFIX ".elf" RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
add_subdirectory(cmake/stm32cubemx)

# Anahtar sözcüksüz biçim zorunlu: üretilen dosya da böyle bağlıyor, CMake ikisinin karışmasına izin vermez.
target_link_libraries(kupuydu_ucus stm32cubemx kupuydu_cekirdek)

# MX_IWDG_Init() üretilir ama 2.7'ye kadar çağrılmaz; watchdog şimdiden başlasaydı kart sürekli resetlenirdi.
set_source_files_properties(Core/Src/main.c PROPERTIES COMPILE_OPTIONS -Wno-unused-function)

# -fno-use-linker-plugin: linker, araçların yolu Türkçe harf içeriyorsa LTO eklentisini yükleyemeyip durur. LTO
# kullanmadığımız için eklentiye gerek yok.
target_link_options(kupuydu_ucus PRIVATE
    -fno-use-linker-plugin
    -T${CMAKE_CURRENT_SOURCE_DIR}/STM32F446xx_FLASH.ld
    -Wl,-Map=${CMAKE_BINARY_DIR}/kupuydu_ucus.map
)
