

add_executable(snx4595_test
    snx4595_test.c
)
target_link_libraries(snx4595_test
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