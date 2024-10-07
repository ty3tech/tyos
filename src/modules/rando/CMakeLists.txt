beginsection("MOD_RANDO")

set(impl_sources
    module.c
    rando.c
)

t3_create_module()



t3_mirrored_link_libraries(${OUT_IMPL_LIB} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_audio
)


endsection()