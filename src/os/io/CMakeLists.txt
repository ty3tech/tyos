beginsection("T3_IO")

set(src_dirs ${CMAKE_CURRENT_LIST_DIR})

list(APPEND src_dirs ${CMAKE_CURRENT_LIST_DIR}/littlefs)
list(APPEND src_dirs ${CMAKE_CURRENT_LIST_DIR}/zlib)

t3_create_lib(
    SRC_DIRS
    ${src_dirs}
    LINK_LIBS
    t3_common
    t3_hal
    t3_core
)

# if ("${HAL_TARGET}" STREQUAL "rp2")
#     log("generating PIO header for snx4595")
#     pico_generate_pio_header(t3_io ${CMAKE_CURRENT_LIST_DIR}/snx4595.pio)
# endif()

endsection()