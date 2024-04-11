beginsection("T3_STM32")


macro(get_target_sources out_var)
    list(APPEND tmp_var
        sys.c
        time.c
        gpio.c
        board.c
        uart.c
    )
    set(${out_var} ${tmp_var} PARENT_SCOPE)
endmacro()


t3_create_std_lib(${HAL_TARGET})
t3_mirrored_link_libraries(${HAL_LIB_NAME} INTERFACE
    t3_hal
    t3_core
    t3_io
    stm32_sdk
)


# add_library(t3_stm32 INTERFACE
#     sys.c
#     time.c
#     gpio.c
#     board.c
#     uart.c
# )
# t3_add_target(t3_stm32)

# t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})

# t3_add_library(${HAL_LIB_NAME}
#     sys.c
#     time.c
#     gpio.c
#     board.c
#     uart.c
# )

# t3_add_include_paths(
#     ${CMAKE_CURRENT_LIST_DIR}/inc
# )
# target_include_directories(${HAL_LIB_NAME} PUBLIC ${CMAKE_CURRENT_LIST_DIR}/inc)

# t3_target_link_libraries(${HAL_LIB_NAME}
#     t3_hal
#     t3_core
#     t3_io
#     # t3_io_pins
#     # t3_io_board
#     stm32_sdk
# )

# t3_configure_target(${HAL_LIB_NAME} INTERFACE)

endsection()