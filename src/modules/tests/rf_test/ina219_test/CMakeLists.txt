beginsection("MOD_INA219_TEST")

set(impl_sources
    module.c
    ina219_test.c
)

t3_create_module()



t3_mirrored_link_libraries(${OUT_IMPL_LIB} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_ic
)


endsection()