beginsection("MOD_MENU")

set(impl_sources
    module.c
    menu.c
    comm.c
    # serializer_test.c
)

t3_create_module()



t3_mirrored_link_libraries(${OUT_IMPL_LIB} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_audio
    t3_gui
)


endsection()