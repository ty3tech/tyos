beginsection("MOD_DISPLAY_TEST")

t3_add_defs(DEBUG=1)

# typedef enum {
#     #if RESX_FONT_FAMILY_ARIAL
#         ARIAL,
#     #endif
#     #if RESX_FONT_FAMILY_ARIALBD
#         ARIALBD,
#     #endif
#     #if RESX_FONT_FAMILY_ARIBLK
#         ARIBLK,
#     #endif
#     #if RESX_FONT_FAMILY_COUSINE_REGULAR
#         COUSINE_REGULAR,
#     #endif
#     #if RESX_FONT_FAMILY_DROIDSANS
#         DROIDSANS,
#     #endif
#     #if RESX_FONT_FAMILY_KARLA_REGULAR
#         KARLA_REGULAR,
#     #endif
#     #if RESX_FONT_FAMILY_KENVECTOR_FUTURE
#         KENVECTOR_FUTURE,
#     #endif
#     #if RESX_FONT_FAMILY_KENVECTOR_FUTURE_THIN
#         KENVECTOR_FUTURE_THIN,
#     #endif
#     #if RESX_FONT_FAMILY_PROGGYCLEAN
#         PROGGYCLEAN,
#     #endif
#     #if RESX_FONT_FAMILY_PROGGYTINY
#         PROGGYTINY,
#     #endif
#     #if RESX_FONT_FAMILY_RALEWAY_BOLD
#         RALEWAY_BOLD,
#     #endif
#     #if RESX_FONT_FAMILY_ROBOTO_BOLD
#         ROBOTO_BOLD,
#     #endif
#     #if RESX_FONT_FAMILY_ROBOTO_LIGHT
#         ROBOTO_LIGHT,
#     #endif
#     #if RESX_FONT_FAMILY_ROBOTO_REGULAR
#         ROBOTO_REGULAR,
#     #endif
#         FONT_FAMILY_COUNT
#     } font_family_t;

t3_inc_resx(
    INC_DEPS
    RESX
        FONT_FAMILY_ROBOTO_REGULAR
        FONT_FAMILY_ROBOTO_BOLD
        FONT_FAMILY_ARIAL
        FONT_FAMILY_COUSINE_REGULAR
        FONT_FAMILY_PROGGY_CLEAN
        FONT_FAMILY_RALEWAY_BOLD
)

set(impl_sources
    module.c
    display_test.c
    flash_fill.c
    px_flood.c
    gui_test.c
    font_test.c
    shapes_test.c
    rel_shapes_test.c
    lvgl_test.c
    simple_st7789.c
    st7789_diag.c
    ssd1309_diag.c
)

t3_create_module()

t3_mirrored_link_libraries(${OUT_IMPL_LIB}
    LIBS
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_ic
    t3_gui
)

if ("${T3_PORT}" STREQUAL "rp2")
t3_mirrored_link_libraries(${OUT_IMPL_LIB}
    LIBS
    ${HAL_LIB_NAME}
)
endif()


endsection()