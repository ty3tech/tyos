beginsection("T3_STM32")

list(APPEND impl_sources
    ${CMAKE_CURRENT_LIST_DIR}/sys.c
    ${CMAKE_CURRENT_LIST_DIR}/time.c
    ${CMAKE_CURRENT_LIST_DIR}/gpio.c
    ${CMAKE_CURRENT_LIST_DIR}/board.c
    ${CMAKE_CURRENT_LIST_DIR}/uart.c
)

t3_target_include_directories(${HAL_LIB_NAME}_headers INTERFACE ${CMAKE_CURRENT_LIST_DIR}/inc)
t3_target_sources(${HAL_LIB_NAME} INTERFACE ${impl_sources})
# t3_create_std_lib(${HAL_TARGET})
t3_mirrored_link_libraries(${HAL_LIB_NAME} INTERFACE
    t3_hal
    t3_io
    t3_sys
    # stm32_sdk
)

endsection()