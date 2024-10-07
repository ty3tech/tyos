beginsection("MOD_SNx4_TEST")

set(impl_sources
    module.c
    snx4_test.c
)

t3_create_module()



t3_mirrored_link_libraries(${OUT_IMPL_LIB} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
)


endsection()