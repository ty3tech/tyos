beginsection("T3_STM32")

list(APPEND impl_sources
    sys.c
    time.c
    gpio.c
    board.c
    # uart.c
)

t3_create_std_lib(${HAL_TARGET})
t3_mirrored_link_libraries(${HAL_LIB_NAME} INTERFACE
    t3_hal
    t3_io
    t3_sys
    stm32_sdk
)

endsection()