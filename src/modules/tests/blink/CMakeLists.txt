beginsection("MOD_BLINK")


t3_add_os_reqs(
    IO_GPIO
    IO_SPI
)

set(impl_sources
    module.c
    blink.c
)

t3_create_module(
    LINK_LIBS
    t3_common
    t3_hal
    t3_core
    t3_io
)


endsection()