cmake_minimum_required(VERSION 3.13)

set(PICO_SDK_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../pico-sdk")
include(${PICO_SDK_PATH}/pico_sdk_init.cmake)

project(kse_1_2 C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(kse_1_2
    src/main.cpp
)

target_include_directories(kse_1_2 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_definitions(kse_1_2 PRIVATE PICO_XOSC_STARTUP_DELAY_MULTIPLIER=64)

target_link_libraries(kse_1_2
    pico_stdlib
    pico_unique_id
    hardware_dma
    hardware_i2c
    hardware_pwm
    hardware_adc
    hardware_spi
)

pico_add_extra_outputs(kse_1_2)
