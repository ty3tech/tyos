beginsection("MOD_TEMPLATE")

set(impl_sources
    module.c
    template.c
)

t3_create_plugin()

var(lib_name)

t3_mirrored_link_libraries(${lib_full_name} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
)


endsection()