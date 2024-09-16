beginsection("PORTS_RP2")

t3_find_var(PICO_BOARD)

log("initializing pico SDK")
pico_sdk_init()

t3_add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/lib)
t3_add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/src)

# TODO: scan all dirs looking for .pio files and compile them here
if ("${HAL_TARGET}" STREQUAL "rp2")
    log("generating PIO header for snx4595")
    pico_generate_pio_header(t3_ic ${T3_SRC_PATH}/os/ic/io/snx4595.pio)
endif()

function(rp2_config_exe exe_target)
    log("Configuring ${exe_target} for RP2, setting linker script to memmap_gtrpal.ld")
    pico_set_linker_script(${exe_target} ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/memmap_gtrpal.ld)
endfunction()

endsection()