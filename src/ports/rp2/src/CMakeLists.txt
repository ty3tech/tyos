beginsection("T3_RP2")

list(APPEND src_dirs
    ${CMAKE_CURRENT_LIST_DIR}
)

t3_get_board_spec(RP2_CHIPSET chipset)

if ("${chipset}" STREQUAL "RP2040")
    list(APPEND src_dirs
        ${CMAKE_CURRENT_LIST_DIR}/rp2040
    )
elseif("${chipset}" STREQUAL "RP2350")
    list(APPEND src_dirs
        ${CMAKE_CURRENT_LIST_DIR}/rp2350
    )
endif()

log("creating t3_rp2 lib with RP2_CHIPSET: ${chipset}, src_dirs: ${src_dirs}")

t3_create_lib(
    LIB_NAME ${HAL_TARGET}
    INC_DIRS ${CMAKE_CURRENT_LIST_DIR}/inc
    SRC_DIRS ${src_dirs}
)



t3_has_reqs(HW_PIO)
if (${OUT_ENABLED})
    add_subdirectory(pio)
endif()


# t3_target_include_directories(${HAL_LIB_NAME}_headers INTERFACE ${CMAKE_CURRENT_LIST_DIR}/inc)
# t3_target_sources(${HAL_LIB_NAME} INTERFACE ${impl_sources})
# t3_create_lib(${HAL_TARGET})

var(PICO_CYW43_SUPPORTED)

# set(PICO_DEFAULT_UART_TX_PIN 8)
# set(PICO_DEFAULT_UART_RX_PIN 9)

macro (add_opt_lib)
    t3_parse_args(
        ""
        ""
        "LIBS CAPS"
        "${ARGN}"
        ""
    )

    foreach(cap_name ${__CAPS})
        t3_has_reqs(${cap_name})
        if (NOT ${OUT_ENABLED})
            warn("skipping link_libs ${__LIBS} because req ${cap_name} is not enabled")
            return()
        endif()
    endforeach()
    
    t3_mirrored_link_libraries(${HAL_LIB_NAME} EXTERN LIBS ${__LIBS})
endmacro()

t3_target_link_libraries(${HAL_LIB_NAME} 
    EXTERN
    LIBS
    pico_stdlib
    pico_runtime
    pico_runtime_init
    pico_standard_link
    pico_printf
    pico_sync
    pico_sync_sem

    hardware_exception
    hardware_structs
    hardware_regs
    # pico_multicore
    pico_async_context_threadsafe_background
)

if (${T3_SEPARATE_LIBS})
    t3_target_link_libraries(${HAL_LIB_NAME}
        LIBS
        t3_common
        t3_hal
        t3_core 
        t3_ic
        t3_sys
    )
endif()

# t3_mirrored_link_libraries(t3_common
#     pico_stdlib
#     pico_runtime
# )

# global_add(HAL_COMMON_LIBS
#     pico_stdlib
#     pico_runtime
# )


# OPTIONAL LIBS BASED ON REQS AND CAPS
add_opt_lib(LIBS pico_rand CAPS HW_RAND)
add_opt_lib(LIBS hardware_pwm CAPS HW_PWM_OUT)
add_opt_lib(LIBS hardware_spi CAPS HW_SPI)
add_opt_lib(LIBS hardware_i2c CAPS HW_I2C)
add_opt_lib(LIBS hardware_adc CAPS HW_ADC)
add_opt_lib(LIBS hardware_flash pico_flash CAPS HW_FLASH)
add_opt_lib(LIBS ${RP2_PIO_LIB_NAME} CAPS HW_PIO)
add_opt_lib(LIBS hardware_uart CAPS HW_UART)
add_opt_lib(LIBS hardware_clocks CAPS HW_CLOCKS)
add_opt_lib(LIBS hardware_timer CAPS HW_TIMER)
add_opt_lib(LIBS hardware_watchdog CAPS HW_WATCHDOG)
add_opt_lib(LIBS hardware_dma CAPS HW_DMA)
add_opt_lib(LIBS hardware_divider CAPS HW_DIVIDER)
add_opt_lib(LIBS pico_multicore CAPS HW_MULTICORE)
add_opt_lib(LIBS hardware_interp CPAS HW_INTERP)

t3_has_os_reqs(NET_WIFI)
# has_caps(NET_WIFI has_wifi)
if (${OUT_ENABLED})
    t3_mirrored_link_libraries(${HAL_LIB_NAME} 
        LIBS
        t3_net
    )
    t3_mirrored_link_libraries(${HAL_LIB_NAME} 
        EXTERN
        LIBS
        pico_lwip_nosys
        pico_cyw43_arch_lwip_threadsafe_background
        rp2_lwip_http_client
        # pico_lwip_http
    )

    t3_add_board_specs(CYW43_LWIP 1)
    target_include_directories(pico_cyw43_arch_lwip_threadsafe_background INTERFACE ${CMAKE_CURRENT_LIST_DIR}/../lib/lwip/inc)
endif()

endsection()