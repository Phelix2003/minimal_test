add_executable(test_sleep_minimal  main.cpp clock_wb.cpp power_management_mini.cpp)


target_link_libraries(test_sleep_minimal 
        pico_stdlib
        hardware_timer
        pico_multicore
        hardware_pio
        deep_sleep
        )

# pico_set_linker_script(test_sleep_minimal ${CMAKE_CURRENT_SOURCE_DIR}/custom/memmap_custom_NO_bootload.ld) 


pico_enable_stdio_uart(test_sleep_minimal  0)
pico_enable_stdio_usb(test_sleep_minimal  1)
pico_add_extra_outputs(test_sleep_minimal)