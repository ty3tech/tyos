beginsection("MOD_TEST_WIFI")

# t3_add_board_specs(WIFI_PWD=\"gA2of96yQsgk\")

t3_add_os_reqs(
    CORE_EVENTS
    CORE_ATOMIC
    IO_SENSORS
    NET_WIFI_SCAN
    NET_WIFI_CLIENT
    NET_HTTP_CLIENT
    NET_HTTP_SERVER
)

t3_create_module()


t3_mirrored_link_libraries(${OUT_IMPL_LIB}
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_net
)

endsection()