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
set(sdkVersion 2.1.1)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.1.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

cmake_minimum_required(VERSION 3.13)

# Pull in FreeRTOS
include($ENV{FREERTOS_KERNEL_PATH}/portable/ThirdParty/GCC/RP2040/FreeRTOS_Kernel_import.cmake)
#include(C:/Users/ivoca/Desktop/excluir/aaaaa/FreeRTOS-Kernel/portable/ThirdParty/GCC/RP2040/FreeRTOS_Kernel_import.cmake)

project(sistema_multissensorial_tls C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# ===== Ajuste de memória (necessário para TLS + MQTT) =====
set(PICO_HEAP_SIZE 73728)
set(PICO_STACK_SIZE 8192)

# 🔥 Heap global do Pico (SDK + lwIP + TLS)
add_compile_definitions(
    PICO_HEAP_SIZE=0x30000   # 192 KB
)

# Initialize the SDK
pico_sdk_init()

add_executable(sistema_multissensorial_tls 
    sistema_multissensorial_tls.c
    src/led.c
    src/mqtt_comm.c
    src/wifi_conn.c
    src/sensors.c
    src/ssd1306_i2c.c
    src/aht10.c
    src/bh1750.c 
    src/tinyml.c 
    src/certificates.c
    #src/tls_socket.c
    #src/tls_client.c  
)

target_compile_definitions(sistema_multissensorial_tls PRIVATE
    MBEDTLS_DEBUG_C
    MBEDTLS_DEBUG_LEVEL=3
)

target_sources(${PROJECT_NAME} PRIVATE
    ${PICO_SDK_PATH}/lib/lwip/src/apps/altcp_tls/altcp_tls_mbedtls_mem.c
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
)

target_compile_options(sistema_multissensorial_tls PRIVATE -Wno-unused-result)

# pull in common dependencies
target_link_libraries(sistema_multissensorial_tls
    pico_stdlib

    # FreeRTOS
    FreeRTOS-Kernel
    FreeRTOS-Kernel-Heap4

    # Hardware
    hardware_adc
    hardware_i2c
    hardware_pwm

    # Wi-Fi + LWIP
    #pico_cyw43_arch_lwip_threadsafe_background
    pico_cyw43_arch_lwip_poll
    pico_lwip
    pico_lwip_mqtt
    pico_lwip_mbedtls

    # 🔐 TLS / mbedTLS
    pico_mbedtls
    pico_mbedtls_crypto
    pico_mbedtls_x509

    pico_cyw43_driver
)

pico_enable_stdio_uart(sistema_multissensorial_tls 0)
pico_enable_stdio_usb(sistema_multissensorial_tls 1)

# create map/bin/hex/uf2 file etc.
pico_add_extra_outputs(sistema_multissensorial_tls)