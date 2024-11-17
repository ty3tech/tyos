beginsection("MOD_UNIT_TEST")

t3_add_os_reqs(
    CORE_LOG
    CORE_RAND
)

t3_create_module()

t3_mirrored_link_libraries(${OUT_IMPL_LIB}
    t3_hal
    t3_core
    t3_sys
    t3_io
)


endsection()