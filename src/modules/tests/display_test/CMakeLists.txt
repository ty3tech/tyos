beginsection("MOD_DISPLAY_TEST")

set(impl_sources
    module.c
    display_test.c
    gui_test.c
)

t3_create_module()

var(lib_name)

t3_mirrored_link_libraries(${lib_full_name} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_ic
    t3_gui
)


endsection()