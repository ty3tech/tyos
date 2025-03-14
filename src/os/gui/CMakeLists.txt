

beginsection("T3_GUI")

# t3_add_defs(NK_IMPLEMENTATION)

t3_create_lib(
    INC_DIRS
    ${CMAKE_CURRENT_LIST_DIR}/inc
    LINK_LIBS
    t3_hal
    t3_core
    t3_io
)

# t3_target_include_directories(${OUT_IMPL_LIB} ${CMAKE_CURRENT_LIST_DIR}/nuklear INC_SCOPE PRIVATE)

endsection()