beginsection("PORTS_RP2")

t3_find_var(PICO_BOARD)

t3_add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/lib)
t3_add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/src)

function(rp2_config_exe exe_target)
    log("Configuring ${exe_target} for RP2, setting linker script to memmap_gtrpal.ld")
    pico_set_linker_script(${exe_target} ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/memmap_gtrpal.ld)
endfunction()

endsection()