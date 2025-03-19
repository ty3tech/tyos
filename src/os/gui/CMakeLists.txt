

beginsection("T3_GUI")

# t3_add_defs(NK_IMPLEMENTATION)

set(src_dirs
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/fonts
    ${CMAKE_CURRENT_LIST_DIR}/elements
)

set(inc_dirs
    ${CMAKE_CURRENT_LIST_DIR}/inc
)

list(APPEND src_dirs ${CMAKE_CURRENT_LIST_DIR}/imaging)
list(APPEND inc_dirs ${CMAKE_CURRENT_LIST_DIR}/imaging)

t3_has_os_reqs(GUI_NUKLEAR)

if (${OUT_ENABLED})
    log("adding nuklear src dir")
    list(APPEND src_dirs ${CMAKE_CURRENT_LIST_DIR}/nuklear)
    list(APPEND inc_dirs ${CMAKE_CURRENT_LIST_DIR}/nuklear)
endif()



t3_create_lib(
    SRC_DIRS
    ${src_dirs}
    INC_DIRS
    ${inc_dirs}
    LINK_LIBS
    t3_hal
    t3_core
    t3_io
)

# t3_target_include_directories(${OUT_IMPL_LIB} ${CMAKE_CURRENT_LIST_DIR}/nuklear INC_SCOPE PRIVATE)

endsection()