beginsection("MOD_DISPLAY_TEST")

set(impl_sources
    module.c
    display_test.c
    gui_test.c
)

t3_create_module()



t3_mirrored_link_libraries(${OUT_IMPL_LIB} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_ic
    t3_gui
)


endsection()