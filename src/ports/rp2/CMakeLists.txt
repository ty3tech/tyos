beginsection("PORTS_RP2")

t3_find_var(PICO_BOARD)

info("initializing pico SDK")


t3_add_subdirectory(${T3_PORTS_PATH}/arm)

t3_add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/lib)
t3_add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/src)


# function(rp2_post_config_exe exe_target)
#     info("Configuring ${exe_target} for RP2, setting linker script to memmap_tyos.ld")
#     pico_set_linker_script(${exe_target} ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/memmap_tyos.ld)
# endfunction()

function (rp2_post_config_exe)
    # if configured for single bin output, these need to be called AFTER
    # the main target is created as they try to attach properties to the target


    if (TARGET pico_stdio_uart)
        pico_enable_stdio_usb(${HAL_LIB_NAME} 1)
    endif()

    if (TARGET pico_stdio_usb)
        pico_enable_stdio_uart(${HAL_LIB_NAME} 0)
    endif()
    

    # if (EXISTS ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/link/${PICO_BOARD}.ld)
    #     info("Configuring ${HAL_LIB_NAME} for RP2, setting linker script to: ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/link/${PICO_BOARD}.ld")
    #     pico_set_linker_script(${HAL_LIB_NAME} ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/link/${PICO_BOARD}.ld)
    # else()
    #     info("Configuring ${HAL_LIB_NAME} for RP2, using default sdk linker script")
    # endif()
    
    # TODO: scan all dirs looking for .pio files and compile them here
    # if ("${HAL_TARGET}" STREQUAL "rp2")
    #     info("generating PIO header for snx4595")
    #     if (${T3_SEPARATE_LIBS})
    #         pico_generate_pio_header(t3_ic ${T3_SRC_PATH}/os/ic/io/snx4595.pio)
    #     else()
    #         pico_generate_pio_header(${HAL_LIB_NAME} ${T3_SRC_PATH}/os/ic/io/snx4595.pio)
    #     endif()
    # endif()
endfunction()

function(rp2_build_exe target)
    beginsection("RP2_BUILD_EXE")

    pico_add_uf2_output(${HAL_LIB_NAME})

    # set file names
    set(elf_file ${target}.elf)
    set(hex_file ${target}.hex)
    set(lst_file ${target}.lst)
    set(map_file ${target}.map)
    set(eeprom_image ${target}-eeprom.hex)
    set(exe_file ${elf_file})

    set (${exe_file}_ELF_TARGET ${elf_file} PARENT_SCOPE)
    set (${exe_file}_HEX_TARGET ${hex_file} PARENT_SCOPE)
    set (${exe_file}_LST_TARGET ${lst_file} PARENT_SCOPE)
    set (${exe_file}_MAP_TARGET ${map_file} PARENT_SCOPE)
    set (${exe_file}_EEPROM_TARGET ${eeprom_file} PARENT_SCOPE)

    
    SET_TARGET_PROPERTIES(${target} PROPERTIES LINKER_LANGUAGE C)
    add_link_options(-Wl,--print-memory-usage)

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -pg")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pg")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -pg")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -pg")

    # TODO: should these be set here? or in toolchain file?
    # set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS}")
    # add_link_options(${CMAKE_C_LINK_FLAGS})


    # set_target_properties(
    #     ${exe_file}
    #     PROPERTIES
    #         COMPILE_FLAGS "${CMAKE_C_FLAGS}"
    #         LINK_FLAGS "${CMAKE_C_LINK_FLAGS}"
    # )

    add_custom_command(
        OUTPUT ${hex_file}
        COMMAND
            ${CMAKE_OBJCOPY} -j .text -j .data -O ihex ${elf_file} ${hex_file}
        COMMAND
            ${CMAKE_SIZE} -x ${elf_file}
        DEPENDS ${target}
    )

    add_custom_command(
        OUTPUT ${lst_file}
        COMMAND
            ${CMAKE_OBJDUMP} -d ${elf_file} > ${lst_file}
        DEPENDS ${target}
    )

    # eeprom
    add_custom_command(
        OUTPUT ${eeprom_image}
        COMMAND
            ${CMAKE_OBJCOPY} -j .eeprom --set-section-flags=.eeprom=alloc,load
                --change-section-lma .eeprom=0 --no-change-warnings
                -O ihex ${elf_file} ${eeprom_image}
        DEPENDS ${target}
    )

    # add_custom_target(
    #     output
    #     ALL
    #     DEPENDS ${hex_file} ${lst_file} ${eeprom_image}
    # )

    # set_target_properties(
    #     output
    #     PROPERTIES
    #         OUTPUT_NAME "${elf_file}"
    # )

    # disassemble
    add_custom_target(
        disassemble_${target}
        ${CMAKE_OBJDUMP} -h -S ${elf_file} > ${target}.lst
        DEPENDS ${target}
    )

    add_custom_command(TARGET tyos POST_BUILD
        COMMAND arm-none-eabi-size ${elf_file} > size.txt
    )

    # add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    #     COMMAND ${CMAKE_COMMAND} -E echo "Generating memory usage report..."
    #     COMMAND ${CMAKE_LINKER} ${CMAKE_C_LINK_FLAGS} ${CMAKE_CXX_LINK_FLAGS} --print-memory-usage > ${CMAKE_BINARY_DIR}/memory_usage.txt
    #     COMMENT "Generating memory usage report"
    # )

    # this is handled by the post_build script
    # add_custom_command(TARGET tyos POST_BUILD
    #     COMMAND python3 ${T3_TOOLS_PATH}/py/post_build.py
    #     COMMENT "RUNNING POST_BUILD SCRIPT"
    # )

    # clean
    # get_directory_property(clean_files ADDITIONAL_MAKE_CLEAN_FILES)
    # set_directory_properties(
    #     PROPERTIES
    #         ADDITIONAL_MAKE_CLEAN_FILES "${map_file}"
    # )

    # upload - with avrdude
    # add_custom_target(
    #     upload_${EXECUTABLE_NAME}
    #     ${AVR_UPLOADTOOL} ${AVR_UPLOADTOOL_BASE_OPTIONS} ${AVR_UPLOADTOOL_OPTIONS}
    #         -U flash:w:${hex_file}
    #         -P ${AVR_UPLOADTOOL_PORT}
    #     DEPENDS ${hex_file}
    #     COMMENT "Uploading ${hex_file} to ${AVR_MCU} using ${AVR_PROGRAMMER}"
    # )

    # upload eeprom only - with avrdude
    # see also bug http://savannah.nongnu.org/bugs/?40142
    # add_custom_target(
    #     upload_${EXECUTABLE_NAME}_eeprom
    #     ${AVR_UPLOADTOOL} ${AVR_UPLOADTOOL_BASE_OPTIONS} ${AVR_UPLOADTOOL_OPTIONS}
    #         -U eeprom:w:${eeprom_image}
    #         -P ${AVR_UPLOADTOOL_PORT}
    #     DEPENDS ${eeprom_image}
    #     COMMENT "Uploading ${eeprom_image} to ${AVR_MCU} using ${AVR_PROGRAMMER}"
    # )
    endsection()
endfunction()




# TODO: add support for compiler/linker flags
# warning: FP registers might be clobbered despite 'interrupt' attribute: compile with '-mgeneral-regs-only'
# -mgeneral-regs-only
t3_get_board_spec(RP2350 is_2350)

if (${is_2350})
    t3_add_compiler_flags("-mgeneral-regs-only")
endif()

if (NOT DEFINED CMAKE_C_COMPILER)
    set(CMAKE_C_COMPILER "arm-none-eabi-gcc")
endif ()

if (NOT DEFINED CMAKE_CXX_COMPILER)
    set(CMAKE_CXX_COMPILER "arm-none-eabi-g++")
endif ()

set(CMAKE_ASM_COMPILER ${CMAKE_C_COMPILER})
set(CMAKE_SIZE "arm-none-eabi-size" CACHE FILEPATH "")
set(CMAKE_OBJCOPY "arm-none-eabi-objcopy" CACHE FILEPATH "")
set(CMAKE_OBJDUMP "arm-none-eabi-objdump" CACHE FILEPATH "")

# include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

get_property(IS_IN_TRY_COMPILE GLOBAL PROPERTY IN_TRY_COMPILE)
if (IS_IN_TRY_COMPILE)
    set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -nostdlib")
    set(CMAKE_CXX_LINK_FLAGS "${CMAKE_CXX_LINK_FLAGS} -nostdlib")
    cmake_print_variables(CMAKE_C_LINK_FLAGS)
endif ()

endsection()