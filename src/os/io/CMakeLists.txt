beginsection("T3_IO")

set(src_dirs ${CMAKE_CURRENT_LIST_DIR})
set(inc_dirs ${CMAKE_CURRENT_LIST_DIR}/inc)


t3_add_opt_list(
    SRC_LIST src_dirs 
    INC_LIST inc_dirs
    OPTIONS ${CMAKE_CURRENT_LIST_DIR}/littlefs
    CAPS OS_IO_LITTLEFS
)

t3_add_opt_list(
    SRC_LIST src_dirs 
    INC_LIST inc_dirs
    OPTIONS ${CMAKE_CURRENT_LIST_DIR}/zlib
    CAPS OS_IO_ZLIB
)

t3_create_lib(
    INC_DIRS ${inc_dirs}
    SRC_DIRS ${src_dirs}
    LINK_LIBS
    t3_common
    t3_hal
    t3_core
)

# if ("${HAL_TARGET}" STREQUAL "rp2")
#     info("generating PIO header for snx4595")
#     pico_generate_pio_header(t3_io ${CMAKE_CURRENT_LIST_DIR}/snx4595.pio)
# endif()

endsection()