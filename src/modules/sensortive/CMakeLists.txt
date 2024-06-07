beginsection("MOD_SENSORTIVE")

t3_add_board_specs(WIFI_PWD=\"gA2of96yQsgk\")

set(impl_sources
    module.c
    sensortive.c
)

t3_create_module()

var(lib_name)

t3_mirrored_link_libraries(${lib_full_name} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_net
)



endsection()