#[[
  FreeRTOS testleri (PC). Gerçek FreeRTOS çekirdeği, Windows uyarlamasıyla çalışır; kart gerekmez.
  Program FreeRTOS'u bir kez başlatıp çıktığı için her senaryo ayrı bir programdır.
]]
add_executable(rtos_testleri test_denetleyici_task.cpp)
target_link_libraries(rtos_testleri PRIVATE kupuydu_rtos)
target_link_options(rtos_testleri PRIVATE -static)

add_test(NAME Rtos.KilitlenenGorevKurtarilir COMMAND rtos_testleri)
set_tests_properties(Rtos.KilitlenenGorevKurtarilir PROPERTIES TIMEOUT 30)
