beginsection("T3_RP2_PIO")


function(rp2_install_pioasm)
    # TODO: run script to build pioasm
    
    # find_program(PIOASM_BIN_PATH pioasm)
    if (NOT EXISTS ${PIOASM_PATH}/build)
        info("pioasm build directory does not exist, creating it")
        file(MAKE_DIRECTORY ${PIOASM_PATH}/build)
    endif()

endfunction()

if (EXISTS ${PIOASM_BIN_PATH})
    info("pioasm found at ${PIOASM_BIN_PATH}")
else()
    error("pioasm not found at ${PIOASM_BIN_PATH}")
endif()

file(GLOB_RECURSE pio_sources ${CMAKE_CURRENT_LIST_DIR}/*.pio)

foreach(pio_source ${pio_sources})
    info("generating PIO header for ${pio_source}")
    run(${PIOASM_BIN_PATH} ${pio_source} ${pio_source}.h)

    # if (${T3_SEPARATE_LIBS})
    #     pico_generate_pio_header(${RP2_PIO_LIB_NAME} ${pio_source} OUTPUT_DIR ${CMAKE_CURRENT_LIST_DIR})
    # else()
    #     pico_generate_pio_header(${T3_EXE_LIB_NAME} ${pio_source} OUTPUT_DIR ${CMAKE_CURRENT_LIST_DIR})
    # endif()
endforeach()

set(RP2_PIO_LIB_NAME ${HAL_LIB_NAME}_pio)
set(RP2_PIO_LIB_NAME ${RP2_PIO_LIB_NAME} PARENT_SCOPE)

t3_create_lib(
    LIB_NAME ${RP2_PIO_LIB_NAME}
    INC_DIRS ${CMAKE_CURRENT_LIST_DIR}
)
set(RP2_PIO_LIB_NAME ${OUT_IMPL_LIB})
set(RP2_PIO_LIB_NAME ${OUT_IMPL_LIB} PARENT_SCOPE)

t3_target_link_libraries(${RP2_PIO_LIB_NAME}
    EXTERN
    LINK_SCOPE PUBLIC
    LIBS
    hardware_pio
)



endsection()