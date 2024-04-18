beginsection("MOD_MENU")

set(impl_sources
    module.c
    audio_player.c
)

t3_create_plugin()

var(lib_name)

t3_mirrored_link_libraries(${lib_full_name} INTERFACE
    t3_hal
    t3_core
    t3_sys
    t3_io
    t3_audio
)


endsection()


# t3_add_executable(gtrpal_menu
#     # gtrpal_menu.h
#     main_stm.c
#     # uart_test.c
# )

# t3_target_link_libraries(gtrpal_menu
#     t3_hal
#     t3_core_time
#     t3_core_log
#     t3_io_pins
#     t3_io_board
#     t3_io_uart
#     stm32_sdk
#     t3_stm32
# )

