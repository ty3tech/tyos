beginsection("T3_RP2")

# list(APPEND impl_sources
#     ${CMAKE_CURRENT_LIST_DIR}/debug_exception.S
# )

t3_create_std_lib(${HAL_TARGET})

# t3_target_include_directories(${HAL_LIB_NAME}_headers INTERFACE ${CMAKE_CURRENT_LIST_DIR}/inc)
# t3_target_sources(${HAL_LIB_NAME} INTERFACE ${impl_sources})
# t3_create_std_lib(${HAL_TARGET})

var(PICO_CYW43_SUPPORTED)

t3_mirrored_link_libraries(${HAL_LIB_NAME} INTERFACE 
    pico_stdlib
    pico_runtime
    pico_standard_link
    pico_printf
    pico_rand
    pico_sync
    pico_sync_sem
    hardware_pwm
    hardware_spi
    hardware_adc
    hardware_flash
    hardware_pio
    hardware_uart
    hardware_clocks
    hardware_timer
    hardware_watchdog
    hardware_dma
    hardware_divider
    pico_multicore

    # pico_lwip
    # pico_cyw43_arch
    # cyw43_driver_picow
    pico_cyw43_arch_lwip_threadsafe_background
    pico_lwip_http
    # pico_cyw43_arch_lwip_poll
    # pico_lwip_mbedtls
    # pico_mbedtls

    t3_hal
    t3_core 
    t3_sys
)

t3_add_board_specs(CYW43_LWIP 1)

pico_enable_stdio_usb(${HAL_LIB_NAME} 0)
pico_enable_stdio_uart(${HAL_LIB_NAME} 1)

target_include_directories(pico_cyw43_arch INTERFACE ${CMAKE_CURRENT_LIST_DIR}/inc/t3/rp2)

endsection()