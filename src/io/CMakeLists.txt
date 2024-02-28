pack(h_list)
t3_add_headers_library(t3_devices ${h_list})

pack(src_list
    ${CMAKE_CURRENT_LIST_DIR}/io.c
    ${CMAKE_CURRENT_LIST_DIR}/pwm.c
    ${CMAKE_CURRENT_LIST_DIR}/sn74hc595.c
)

pack(lib_list
    # hardware_pwm
)

t3_add_impl_library(t3_devices ${src_list} ${lib_list})

t3_mirrored_target_link_libraries(t3_devices INTERFACE hardware_pwm)