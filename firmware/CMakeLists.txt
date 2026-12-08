# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

include(pico_sdk_import.cmake)

project(clock C CXX ASM)

pico_sdk_init()

add_executable(clock astro.c calc.c clock.c const.c set.c unit.c work.c)

pico_set_program_name(clock "clock")
pico_add_extra_outputs(clock)
pico_set_program_version(clock "0.1")

pico_enable_stdio_uart(clock 1)
pico_enable_stdio_usb(clock 1)

pico_generate_pio_header(clock ${CMAKE_CURRENT_LIST_DIR}/parallel.pio)

target_include_directories(clock PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(clock pico_multicore pico_stdlib pico_sync hardware_pio)
