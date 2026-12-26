#[[
  Kök derleme dosyası.
  İki hedef var: masaüstü (PC testleri ve simülatör) ve kart (stm32). Hangisinin derleneceğini ön ayar seçer.
  Neden tek CMake? Aynı kaynak kodu hem PC'de test etmek hem karta yüklemek için iki ayrı proje tutmayalım.
]]
cmake_minimum_required(VERSION 3.20)
project(cubesat_hata_toleransli_isletim_sistemi VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # VS Code IntelliSense için

option(KUPUYDU_TESTLER "PC birim testlerini derle" ON)
option(KUPUYDU_SIMULATOR "PC deney simülatörünü (D1, D2, D3) derle" ON)
option(KUPUYDU_KART "Kart programını (NUCLEO-F446RE) derle" OFF)

# Projenin uyarı kuralları (KOD_STANDART §1). Tüm hedefler buna bağlanır.
add_library(kupuydu_ayarlar INTERFACE)
target_compile_options(kupuydu_ayarlar INTERFACE -Wall -Wextra -Wpedantic -Werror)

# Uçuş kodunun dil kısıtları. PRIVATE bağlanır: GoogleTest exception ve RTTI ister, kısıt testlere geçmemeli.
add_library(kupuydu_ucus_kisitlari INTERFACE)
target_compile_options(kupuydu_ucus_kisitlari INTERFACE -fno-exceptions -fno-rtti)

# Donanımdan bağımsız çekirdek. Yeni .cpp dosyası ekleyince bu listeye yaz.
add_library(kupuydu_cekirdek STATIC
    kaynak/hata_tolerans/bellek_tarayici.cpp
    kaynak/hata_tolerans/hamming_secded.cpp
    kaynak/hata_tolerans/reset_kaydi.cpp
    kaynak/hata_tolerans/task_denetleyici.cpp
    kaynak/ortak/crc16.cpp
    kaynak/ortak/dogrula.cpp
)
target_include_directories(kupuydu_cekirdek PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/kaynak)
target_link_libraries(kupuydu_cekirdek PUBLIC kupuydu_ayarlar PRIVATE kupuydu_ucus_kisitlari)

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

if(KUPUYDU_KART)
    enable_language(ASM) # Başlangıç kodu (startup) assembly ile yazılı.
    add_subdirectory(kaynak/platform/stm32f4)
endif()

if(KUPUYDU_TESTLER)
    enable_testing()
    add_subdirectory(testler/birim)
endif()
