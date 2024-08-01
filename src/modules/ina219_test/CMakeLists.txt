beginsection("MOD_INA219_TEST")

set(impl_sources
    module.c
    ina219_test.c
)

t3_create_module()

var(lib_name)

t3_mirrored_link_libraries(${lib_full_name} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_dev
)


endsection()