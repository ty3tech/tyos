beginsection("MOD_GUI_TEST")

set(impl_sources
    module.c
    gui_test.c
)

t3_create_module()



t3_mirrored_link_libraries(${OUT_IMPL_LIB} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
)


endsection()