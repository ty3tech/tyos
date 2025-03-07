

beginsection("T3_GUI")

t3_add_defs(NK_IMPLEMENTATION)

t3_create_lib(
    LINK_LIBS
    t3_hal
    t3_core
    t3_io
    t3_lib_nuklear
)

endsection()