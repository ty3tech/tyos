beginsection("T3_IC")

t3_create_lib(
    LINK_LIBS
    t3_common
    t3_hal
    t3_core
    t3_io
    t3_gui
)

# if ("${HAL_TARGET}" STREQUAL "rp2")
#     info("generating PIO header for snx4595")
#     pico_generate_pio_header(t3_dev ${CMAKE_CURRENT_LIST_DIR}/snx4595.pio)
# endif()

endsection()