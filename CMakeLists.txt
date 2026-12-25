#[[
  Kök derleme dosyası.
  Şimdilik yalnızca masaüstü (PC) hedefi var. Kart hedefi (stm32) Faz 2'de CubeMX çıktısıyla eklenecek.
  Neden tek CMake? Aynı kaynak kodu hem PC'de test etmek hem karta yüklemek için iki ayrı proje tutmayalım.
]]
cmake_minimum_required(VERSION 3.20)
project(cubesat_hata_toleransli_isletim_sistemi VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # VS Code IntelliSense için

option(KUPUYDU_TESTLER "PC birim testlerini derle" ON)

# Projenin uyarı ve dil kuralları (KOD_STANDART §1). Tüm hedefler buna bağlanır.
add_library(kupuydu_ayarlar INTERFACE)
target_compile_options(kupuydu_ayarlar INTERFACE -Wall -Wextra -Wpedantic -Werror -fno-exceptions -fno-rtti)

# Donanımdan bağımsız çekirdek. Yeni .cpp dosyası ekleyince bu listeye yaz.
add_library(kupuydu_cekirdek STATIC
    kaynak/hata_tolerans/bellek_tarayici.cpp
    kaynak/hata_tolerans/hamming_secded.cpp
    kaynak/ortak/crc16.cpp
    kaynak/ortak/dogrula.cpp
)
target_include_directories(kupuydu_cekirdek PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/kaynak)
target_link_libraries(kupuydu_cekirdek PUBLIC kupuydu_ayarlar)

if(KUPUYDU_TESTLER)
    enable_testing()
    add_subdirectory(testler/birim)
endif()
