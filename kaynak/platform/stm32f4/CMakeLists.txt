#[[
  Kart programı (NUCLEO-F446RE).
  Donanım kodunu STM32CubeMX üretir: ayar dosyası stm32f4.ioc, çıktısı Core/, Drivers/ ve cmake/stm32cubemx/.
  Üretilen dosyalar elle değiştirilmez; yalnızca "USER CODE" blokları arasına yazılanlar yeniden üretimde korunur.
]]

# CubeMX'in ürettiği CMake dosyası kaynakları bu adı taşıyan hedefe ekler. Değişiklik yalnızca bu klasörde geçerlidir.
set(CMAKE_PROJECT_NAME kupuydu_ucus)

# FreeRTOS çekirdeği (ucuncu_parti/FreeRTOS-Kernel, submodule). Ayarları FreeRTOSConfig.h'dedir. FREERTOS_HEAP
# bilerek verilmez: dinamik bellek yönetimi derlemeye hiç girmez (K-010).
add_library(freertos_config INTERFACE)
target_include_directories(freertos_config SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
set(FREERTOS_PORT GCC_ARM_CM4F CACHE STRING "" FORCE)
add_subdirectory(${CMAKE_SOURCE_DIR}/ucuncu_parti/FreeRTOS-Kernel ${CMAKE_BINARY_DIR}/freertos EXCLUDE_FROM_ALL SYSTEM)

add_executable(kupuydu_ucus
    uart_driver.cpp
    uygulama.cpp
    ${CMAKE_SOURCE_DIR}/kaynak/rtos/log_task.cpp
)
set_target_properties(kupuydu_ucus PROPERTIES SUFFIX ".elf" RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
add_subdirectory(cmake/stm32cubemx)

# Anahtar sözcüksüz biçim zorunlu: üretilen dosya da böyle bağlıyor, CMake ikisinin karışmasına izin vermez.
target_link_libraries(kupuydu_ucus stm32cubemx kupuydu_cekirdek freertos_kernel)

# MX_IWDG_Init() üretilir ama 2.7'ye kadar çağrılmaz; watchdog şimdiden başlasaydı kart sürekli resetlenirdi.
set_source_files_properties(Core/Src/main.c PROPERTIES COMPILE_OPTIONS -Wno-unused-function)

# -fno-use-linker-plugin: linker, araçların yolu Türkçe harf içeriyorsa LTO eklentisini yükleyemeyip durur. LTO
# kullanmadığımız için eklentiye gerek yok.
target_link_options(kupuydu_ucus PRIVATE
    -fno-use-linker-plugin
    -T${CMAKE_CURRENT_SOURCE_DIR}/STM32F446xx_FLASH.ld
    -Wl,-Map=${CMAKE_BINARY_DIR}/kupuydu_ucus.map
)

# Karta yükleme: cmake --build --preset stm32 --target yukle
# Dosya göreli yolla verilir: yükleyici, Türkçe harf içeren tam yolu reddediyor.
file(GLOB YUKLEYICI_KLASORLERI "$ENV{LOCALAPPDATA}/stm32cube/bundles/programmer/*/bin")
find_program(STM32_YUKLEYICI STM32_Programmer_CLI PATHS ${YUKLEYICI_KLASORLERI} NO_CMAKE_FIND_ROOT_PATH)
if(STM32_YUKLEYICI)
    add_custom_target(yukle
        COMMAND ${STM32_YUKLEYICI} --connect port=SWD --write $<TARGET_FILE_NAME:kupuydu_ucus> --verify --start
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        DEPENDS kupuydu_ucus
        COMMENT "Program karta yükleniyor"
        VERBATIM
    )
endif()
