beginsection("MOD_MENU")

set(impl_sources
    module.c
    menu.c
    comm.c
    # serializer_test.c
)

t3_create_plugin()

var(lib_name)

t3_mirrored_link_libraries(${lib_full_name} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_audio
    t3_gui
)


endsection()