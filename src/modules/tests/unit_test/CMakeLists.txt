beginsection("MOD_UNIT_TEST")

t3_add_os_reqs(
    CORE_LOG
    CORE_TIME
    CORE_RAND
    IO_IRQ
)

# t3_option(CFG_SYS_SYSTICK_ENABLED bool TRUE)

t3_create_module()

t3_mirrored_link_libraries(${OUT_IMPL_LIB}
    t3_hal
    t3_core
    t3_sys
    t3_io
)


endsection()