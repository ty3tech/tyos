t3_add_library(t3_avr
    core.c
    io.c
    uart.c
)

t3_configure_target(t3_avr)

t3_target_link_libraries(t3_avr 
    t3_config
    t3_hal
    t3_core 
)


# pack(src_list
#     ${CMAKE_CURRENT_LIST_DIR}/core.c
# )

# t3_add_impl_library(t3_avr ${src_list})

