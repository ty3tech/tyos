pack(h_list
)
t3_add_headers_library(t3_core)

target_link_libraries(t3_core_headers INTERFACE t3_config)

pack(src_list
    ${CMAKE_CURRENT_LIST_DIR}/core.c
    ${CMAKE_CURRENT_LIST_DIR}/math.c
    ${CMAKE_CURRENT_LIST_DIR}/plot.c
    ${CMAKE_CURRENT_LIST_DIR}/rand.c
    ${CMAKE_CURRENT_LIST_DIR}/hash.c
    ${CMAKE_CURRENT_LIST_DIR}/log.c
    ${CMAKE_CURRENT_LIST_DIR}/time.c
    ${CMAKE_CURRENT_LIST_DIR}/events.c
)

pack(lib_list
    # hardware_pwm
)

t3_add_impl_library(t3_core ${src_list})

target_link_libraries(t3_core INTERFACE t3_config)

t3_mirrored_target_link_libraries(t3_core INTERFACE 
    pico_stdlib 
    pico_runtime
    pico_rand 
    hardware_dma
)