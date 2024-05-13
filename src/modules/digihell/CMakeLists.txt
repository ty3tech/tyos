beginsection("MOD_DIGIHELL")

set(impl_sources
    module.c
    digihell.c
    comm.c
    # async.c
    # gtr_player.c
)

t3_create_plugin()

var(lib_name)

t3_mirrored_link_libraries(${lib_full_name} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_audio

    # pico_multicore
    # pico_sync_sem
    # hardware_dma
)


endsection()