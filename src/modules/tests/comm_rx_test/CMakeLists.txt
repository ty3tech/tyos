beginsection("MOD_COMM_RX_TEST")

set(impl_sources
    comm.c
    module.c
)

t3_create_module()

var(lib_name)

t3_mirrored_link_libraries(${lib_full_name} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_audio
)


endsection()