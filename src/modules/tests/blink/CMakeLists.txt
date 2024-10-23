beginsection("MOD_BLINK")

macro(caps lib cap)

endmacro()

caps(IO GPIO)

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