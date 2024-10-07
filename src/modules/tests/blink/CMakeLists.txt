beginsection("MOD_BLINK")

set(impl_sources
    module.c
    blink.c
)

t3_create_module()

var(OUT_IMPL_LIB)

t3_mirrored_link_libraries(${OUT_IMPL_LIB} INTERFACE
    t3_common
    t3_hal
    t3_core
    t3_io
)


endsection()