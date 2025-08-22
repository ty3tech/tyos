

beginsection("T3_GUI")

# t3_add_defs(NK_IMPLEMENTATION)

set(src_dirs
    ${CMAKE_CURRENT_LIST_DIR}
)

set(inc_dirs
    ${CMAKE_CURRENT_LIST_DIR}/inc
)

set(link_libs
    t3_hal
    t3_core
    t3_io
    t3_audio
)

set(ext_link_libs "")

t3_add_opt_list(
    ROOT_DIR ${CMAKE_CURRENT_LIST_DIR}
    OPTIONS fonts
    CAPS OS_GUI_FONTS
)

t3_add_opt_list(
    ROOT_DIR ${CMAKE_CURRENT_LIST_DIR}
    OPTIONS elements
    CAPS OS_GUI_ELEMENTS
)

t3_add_opt_list(
    ROOT_DIR ${CMAKE_CURRENT_LIST_DIR}
    # OPTIONS fonts/decoder
    LINK_LIST ext_link_libs
    LINK_LIB t3_lib_mcufont
    CAPS OS_GUI_MCU_FONTS
)

# list(APPEND src_dirs ${CMAKE_CURRENT_LIST_DIR}/fonts/decoder)
# list(APPEND inc_dirs ${CMAKE_CURRENT_LIST_DIR}/fonts/decoder)

t3_add_opt_list(
    ROOT_DIR ${CMAKE_CURRENT_LIST_DIR}
    OPTIONS imaging
    CAPS OS_GUI_IMAGING
)

# list(APPEND src_dirs ${CMAKE_CURRENT_LIST_DIR}/imaging)
# list(APPEND inc_dirs ${CMAKE_CURRENT_LIST_DIR}/imaging)

# list(APPEND src_dirs
#     ${CMAKE_CURRENT_LIST_DIR}
#     ${CMAKE_CURRENT_LIST_DIR}/fonts
#     ${CMAKE_CURRENT_LIST_DIR}/elements
# )

# t3_has_os_reqs(GUI_NUKLEAR)

# if (${OUT_ENABLED})
#     info("adding nuklear src dir")
#     list(APPEND src_dirs ${CMAKE_CURRENT_LIST_DIR}/nuklear)
#     list(APPEND inc_dirs ${CMAKE_CURRENT_LIST_DIR}/nuklear)
# endif()

t3_add_opt_list(
    ROOT_DIR ${CMAKE_CURRENT_LIST_DIR}
    OPTIONS nuklear
    CAPS OS_GUI_NUKLEAR
)

t3_add_opt_list(
    ROOT_DIR ${CMAKE_CURRENT_LIST_DIR}
    OPTIONS tyui
    CAPS OS_GUI_TYUI
)

t3_add_opt_list(
    ROOT_DIR ${CMAKE_CURRENT_LIST_DIR}
    OPTIONS lvgl
    LINK_LIST ext_link_libs
    LINK_LIB lvgl::lvgl
    CAPS OS_GUI_LVGL
)

t3_create_lib(
    SRC_DIRS
    ${src_dirs}
    INC_DIRS
    ${inc_dirs}
    LINK_LIBS
    ${link_libs}
)

if (NOT "${ext_link_libs}" STREQUAL "")
    info("adding EXTERN link_libs to ${OUT_IMPL_LIB}: ${ext_link_libs}")
    t3_mirrored_link_libraries(${OUT_IMPL_LIB} EXTERN ${ext_link_libs})
endif()
endsection()