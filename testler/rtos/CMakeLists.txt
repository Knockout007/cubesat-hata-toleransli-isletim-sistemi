#[[
  FreeRTOS testleri (PC). Gerçek FreeRTOS çekirdeği, Windows uyarlamasıyla çalışır; kart gerekmez.
  Program FreeRTOS'u bir kez başlatıp çıktığı için her senaryo ayrı bir programdır.
]]
function(rtos_senaryosu ad kaynak)
    add_executable(${ad} ${kaynak})
    target_link_libraries(${ad} PRIVATE kupuydu_rtos)
    target_link_options(${ad} PRIVATE -static)
    add_test(NAME Rtos.${ad} COMMAND ${ad})
    # RUN_SERIAL: Windows uyarlaması bütün programları aynı işlemci çekirdeğine bağlar; ctest -j ile birlikte
    # çalışsalar birbirlerini aç bırakırlardı.
    set_tests_properties(Rtos.${ad} PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE)
endfunction()

rtos_senaryosu(KilitlenenGorevKurtarilir test_denetleyici_task.cpp)
rtos_senaryosu(KurtarmaBiterseWatchdogBeslenmez test_watchdog_besleme.cpp)
rtos_senaryosu(BellekIhlaliKurtarilir test_bellek_ihlali.cpp)
rtos_senaryosu(BellekTaranir test_bellek_tarama.cpp)
rtos_senaryosu(FaydaliYukOlcumYapar test_faydali_yuk.cpp)
rtos_senaryosu(GucKarariOylanir test_guc_oylama.cpp)
rtos_senaryosu(HaberlesmeKomutAlirTelemetriGonderir test_haberlesme.cpp)
rtos_senaryosu(HakemSaydiklariniYazar test_hakem.cpp)
rtos_senaryosu(I2cHattiPaylasilir test_paylasilan_i2c.cpp)
rtos_senaryosu(KomutlaHataUretilirVeKurtarilir test_hata_enjektoru.cpp)
rtos_senaryosu(YiginTasmasiKurtarilir test_yigin_tasmasi.cpp)
