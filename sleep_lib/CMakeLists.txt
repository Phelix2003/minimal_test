
# Sleep library CMakeLists.txt for test_sleep_minimal

# Add DS3231 library (minimal version)
add_library(DS3231_mini INTERFACE)
target_include_directories(DS3231_mini INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_sources(DS3231_mini INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/DS3231.cpp
)
target_link_libraries(DS3231_mini INTERFACE pico_stdlib hardware_i2c)

# Add Dormant library (minimal version)
add_library(dormant_lib_mini 
    ${CMAKE_CURRENT_SOURCE_DIR}/Dormant.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DormantNotification.cpp
)
target_include_directories(dormant_lib_mini PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(dormant_lib_mini PUBLIC pico_stdlib)

# Add DeepSleep library (minimal version)
add_library(deep_sleep_mini 
    ${CMAKE_CURRENT_SOURCE_DIR}/DeepSleep.cpp
)
target_include_directories(deep_sleep_mini PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(deep_sleep_mini PUBLIC
    DS3231_mini
    dormant_lib_mini
    pico_stdlib
    hardware_i2c
    hardware_rtc
    hardware_clocks
    hardware_rosc
    pico_sleep
)

# Create sleep_lib target that includes all
add_library(sleep_lib INTERFACE)
target_link_libraries(sleep_lib INTERFACE deep_sleep_mini dormant_lib_mini DS3231_mini)
