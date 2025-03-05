beginsection("MOD_SNx4_TEST")

t3_add_os_reqs(
    CORE_RAND

    IC_SNx4
    IC_SNx4595
    IC_SNx4165
)

set(impl_sources
    module.c
    snx4_test.c
)

t3_create_module()



t3_mirrored_link_libraries(${OUT_IMPL_LIB}
    t3_hal
    t3_core
    t3_sys
    t3_io
)


endsection()