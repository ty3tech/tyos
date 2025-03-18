beginsection("MOD_DISPLAY_TEST")

t3_add_defs(DEBUG=1)

if ("${T3_PORT}" STREQUAL "rp2")
t3_add_hal_reqs(
    PIO
)
endif()

t3_add_os_reqs(
    CORE_TIME
    CORE_RAND
    CORE_MATH2DF

    IO_BOARD
    IO_SPI
    IO_I2C
    IO_DMA
    IO_IRQ
    IO_ADC
    IO_PWM_OUT
    IO_CONTROLS
    IC_DISPLAYS
    IC_DISPLAYS_FRAME_BUF
    IC_DISPLAYS_SSD1306
    IC_DISPLAYS_SSD1309
    IC_DISPLAYS_SSD1351
    IC_DISPLAYS_ST7735
    IC_DISPLAYS_ST7789v2
    
    GUI_DRAWING
    GUI_CANVAS
    GUI_FONTS
    GUI_ELEMENTS
    GUI_ASCII_FONTS
    GUI_GFX_FONTS
)


set(impl_sources
    module.c
    display_test.c
    gui_test.c
)

t3_create_module()

t3_mirrored_link_libraries(${OUT_IMPL_LIB}
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_ic
    t3_gui
)

if ("${T3_PORT}" STREQUAL "rp2")
t3_mirrored_link_libraries(${OUT_IMPL_LIB}
    ${HAL_LIB_NAME}
)
endif()


endsection()