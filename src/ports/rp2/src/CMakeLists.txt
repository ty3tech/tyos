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

info("creating t3_rp2 lib with RP2_CHIPSET: ${chipset}, src_dirs: ${src_dirs}")

t3_create_lib(
    LIB_NAME ${HAL_TARGET}
    INC_DIRS ${CMAKE_CURRENT_LIST_DIR}/inc
    SRC_DIRS ${src_dirs}
)

# if SEPARATE_LIBS is off, the HAL_LIB_NAME is the same as the the EXE_NAME (tyos)
# if (NOT "${OUT_IMPL_LIB}" STREQUAL "${HAL_LIB_NAME}")
#     error("OUT_IMPL_LIB (${OUT_IMPL_LIB}) does not match HAL_LIB_NAME (${HAL_LIB_NAME})")
#     set(OUT_IMPL_LIB ${HAL_LIB_NAME} PARENT_SCOPE)
# endif()



t3_has_reqs(HAL_PIO)
if (${OUT_ENABLED})
    

    add_subdirectory(pio)
    t3_target_link_libraries(${HAL_LIB_NAME}
        EXTERN
        LINK_SCOPE PUBLIC
        LIBS ${RP2_PIO_LIB_NAME}
    )
endif()


# t3_target_include_directories(${HAL_LIB_NAME}_headers INTERFACE ${CMAKE_CURRENT_LIST_DIR}/inc)
# t3_target_sources(${HAL_LIB_NAME} INTERFACE ${impl_sources})
# t3_create_lib(${HAL_TARGET})

var(PICO_CYW43_SUPPORTED)

# set(PICO_DEFAULT_UART_TX_PIN 8)
# set(PICO_DEFAULT_UART_RX_PIN 9)

# has moved into target.cmake as a more general solution
# macro (add_opt_lib)
#     t3_parse_args(
#         ""
#         ""
#         "LIBS CAPS"
#         "${ARGN}"
#         ""
#     )

#     foreach(cap_name ${__CAPS})
#         t3_has_reqs(${cap_name})
#         if (NOT ${OUT_ENABLED})
#             warn("skipping link_libs ${__LIBS} because req ${cap_name} is not enabled")
#             return()
#         endif()
#     endforeach()
    
#     t3_mirrored_link_libraries(${HAL_LIB_NAME} EXTERN LIBS ${__LIBS})
# endmacro()

t3_target_link_libraries(${HAL_LIB_NAME} 
    EXTERN
    LIBS
    pico_standard_link
    pico_stdlib
    pico_runtime
    pico_runtime_init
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

if (TARGET pico_stdio_uart)
    t3_add_opt_libs(${HAL_LIB_NAME} LIBS pico_stdio_uart CAPS HAL_UART)
    t3_add_defs("RP2_STDIO_UART_ENABLED=1")
    endif()

# if (TARGET pico_stdio_usb)
#     t3_add_opt_libs(${HAL_LIB_NAME} LIBS pico_stdio_usb CAPS HAL_USB)
#     t3_add_defs("RP2_STDIO_USB_ENABLED=1")
# endif()


# OPTIONAL LIBS BASED ON REQS AND CAPS
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_pio ${RP2_PIO_LIB_NAME} CAPS HAL_PIO)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS pico_rand CAPS HAL_RAND)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_pwm CAPS HAL_PWM_OUT)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_spi CAPS HAL_SPI)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_i2c CAPS HAL_I2C)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_adc CAPS HAL_ADC)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_usb pico_stdio_usb CAPS HAL_USB)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_flash pico_flash CAPS HAL_FLASH)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_uart CAPS HAL_UART)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_clocks CAPS HAL_CLOCKS)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_timer CAPS HAL_TIMER)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_watchdog CAPS HAL_WATCHDOG)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_dma CAPS HAL_DMA)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_divider CAPS HAL_DIVIDER)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS pico_multicore CAPS HAL_MULTICORE)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS pico_multicore CAPS HAL_CPU)
t3_add_opt_libs(${HAL_LIB_NAME} LIBS hardware_interp CAPS HAL_INTERP)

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