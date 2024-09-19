beginsection("MOD_SNx4_TEST")

set(impl_sources
    module.c
    snx4_test.c
)

t3_create_module()

var(lib_name)

t3_mirrored_link_libraries(${lib_full_name} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
)


endsection()