

add_executable(sn74595_test
    sn74595_test.c
)
target_link_libraries(sn74595_test
    t3_io
    t3_lib_binn
)


add_executable(binn_test
    binn_test.c
)
target_link_libraries(binn_test INTERFACE
    t3_core
    t3_io
    t3_lib_binn
)