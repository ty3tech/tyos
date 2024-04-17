# t3_add_library(t3_avr
#     core.c
#     board.c
#     io.c
#     uart.c
# )



if(EXISTS ${CMAKE_CURRENT_LIST_DIR}/boards/${AVR_MCU}/${AVR_MCU}.h)
    log("including board implementation: ${AVR_MCU}")
    set(AVR_BOARD_IMPL ${CMAKE_CURRENT_LIST_DIR}/boards/${AVR_MCU}/${AVR_MCU}.c)
    set(AVR_BOARD_INC ${CMAKE_CURRENT_LIST_DIR}/boards/${AVR_MCU})
    
    t3_add_include_paths(${CMAKE_CURRENT_LIST_DIR}/boards/${AVR_MCU})
    # target_include_directories(t3_avr PUBLIC ${CMAKE_CURRENT_LIST_DIR}/boards/${AVR_MCU})
    # t3_target_sources(t3_avr PUBLIC
    #     ${CMAKE_CURRENT_LIST_DIR}/boards/${AVR_MCU}/${AVR_MCU}.c
    # )
else()
    message("implementation files do not exist at: boards/${AVR_MCU}")
    message(FATAL_ERROR "Undefined or unsupported AVR board: ${AVR_MCU}")
endif()



macro(post_configure_target target)
    target_include_directories(${target} PUBLIC ${AVR_BOARD_INC})
    target_sources(${target} PUBLIC ${AVR_BOARD_IMPL})
endmacro()


# t3_configure_target(t3_avr)

# t3_target_link_libraries(t3_avr 
#     # t3_config
#     t3_hal
#     t3_core_log
#     t3_io_io
#     t3_io_uart
#     t3_io_board
# )


# pack(src_list
#     ${CMAKE_CURRENT_LIST_DIR}/core.c
# )

# t3_add_impl_library(t3_avr ${src_list})

