beginsection("T3_RP2")

# list(APPEND impl_sources
#     ${CMAKE_CURRENT_LIST_DIR}/debug_exception.S
# )

t3_create_lib(LIB_NAME ${HAL_TARGET})

# t3_target_include_directories(${HAL_LIB_NAME}_headers INTERFACE ${CMAKE_CURRENT_LIST_DIR}/inc)
# t3_target_sources(${HAL_LIB_NAME} INTERFACE ${impl_sources})
# t3_create_lib(${HAL_TARGET})

var(PICO_CYW43_SUPPORTED)

set(PICO_DEFAULT_UART_TX_PIN 8)
set(PICO_DEFAULT_UART_RX_PIN 9)


t3_mirrored_link_libraries(${HAL_LIB_NAME} INTERFACE 
    pico_stdlib
    pico_runtime
    pico_runtime_init
    pico_standard_link
    pico_printf
    pico_rand
    pico_sync
    pico_sync_sem
    hardware_pwm
    hardware_spi
    hardware_i2c
    hardware_adc
    hardware_flash
    hardware_pio
    hardware_uart
    hardware_clocks
    hardware_timer
    hardware_watchdog
    hardware_dma
    hardware_divider
    hardware_exception
    hardware_structs
    hardware_regs
    pico_multicore
    pico_async_context_threadsafe_background


    t3_common
    t3_hal
    t3_core 
    t3_sys
)

pico_enable_stdio_usb(${HAL_LIB_NAME} 0)
pico_enable_stdio_uart(${HAL_LIB_NAME} 1)



has_caps(NET_WIFI has_wifi)
if (${has_wifi})
    t3_mirrored_link_libraries(${HAL_LIB_NAME} INTERFACE 
        t3_net

        pico_lwip_nosys
        pico_cyw43_arch_lwip_threadsafe_background
        rp2_lwip_http_client
        # pico_lwip_http
    )

    t3_add_board_specs(CYW43_LWIP 1)
    target_include_directories(pico_cyw43_arch_lwip_threadsafe_background INTERFACE ${CMAKE_CURRENT_LIST_DIR}/../lib/lwip/inc)
endif()

endsection()