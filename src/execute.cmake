if (NOT TARGET _t3_execute_marker)
    add_library(_t3_execute_marker INTERFACE)

    function(t3_add_os_executable target_name)
        if(NOT ARGN)
            error("No source files given for ${target_name}.")
        endif(NOT ARGN)

        beginsection("OS_EXE")

        
        # set file names
        set(elf_file ${target_name}.elf)
        set(hex_file ${target_name}.hex)
        set(lst_file ${target_name}.lst)
        set(map_file ${target_name}.map)
        set(eeprom_image ${target_name}-eeprom.hex)
        set(exe_file ${elf_file})

        set (${exe_file}_ELF_TARGET ${elf_file} PARENT_SCOPE)
        set (${exe_file}_HEX_TARGET ${hex_file} PARENT_SCOPE)
        set (${exe_file}_LST_TARGET ${lst_file} PARENT_SCOPE)
        set (${exe_file}_MAP_TARGET ${map_file} PARENT_SCOPE)
        set (${exe_file}_EEPROM_TARGET ${eeprom_file} PARENT_SCOPE)

        # elf file
        add_executable(${target_name} ${ARGN})
        # add_executable(${elf_file} EXCLUDE_FROM_ALL ${ARGN})

        SET_TARGET_PROPERTIES(${target_name} PROPERTIES LINKER_LANGUAGE C)

        var(CMAKE_C_FLAGS)
        var(CMAKE_C_LINK_FLAGS)
        var(CMAKE_CXX_LINK_FLAGS)
        
        # get_target_property(link_flags_prop ${exe_file} LINK_FLAGS)
        # get_target_property(compile_flags_prop ${exe_file} COMPILE_FLAGS)
        # target_link_libraries(${exe_file} PRIVATE ${CMAKE_C_LINK_FLAGS})
        
        # var(compile_flags_prop)
        # var(link_flags_prop)

        # target_compile_options(${exe_file} PRIVATE ${CMAKE_C_FLAGS})
        # target_link_options(${exe_file} PRIVATE ${CMAKE_C_LINK_FLAGS})
        set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS}")
        add_link_options(${CMAKE_C_LINK_FLAGS})
        
        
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
            DEPENDS ${target_name}
        )

        add_custom_command(
            OUTPUT ${lst_file}
            COMMAND
                ${CMAKE_OBJDUMP} -d ${elf_file} > ${lst_file}
            DEPENDS ${target_name}
        )

        # eeprom
        add_custom_command(
            OUTPUT ${eeprom_image}
            COMMAND
                ${CMAKE_OBJCOPY} -j .eeprom --set-section-flags=.eeprom=alloc,load
                    --change-section-lma .eeprom=0 --no-change-warnings
                    -O ihex ${elf_file} ${eeprom_image}
            DEPENDS ${target_name}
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
            disassemble_${target_name}
            ${CMAKE_OBJDUMP} -h -S ${elf_file} > ${target_name}.lst
            DEPENDS ${target_name}
        )

        add_custom_command(TARGET gtrpal POST_BUILD
            COMMAND arm-none-eabi-size ${elf_file}
        )

        add_custom_command(TARGET gtrpal POST_BUILD
            COMMAND arm-none-eabi-size ${elf_file} > size.txt
        )

        add_custom_command(TARGET TARGET gtrpal POST_BUILD
            COMMAND python3 ${T3_TOOLS_PATH}/py/post_build.py
            COMMENT "RUNNING POST BUILD SCRIPT"
        )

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


        # if (COMMAND t3_add_custom_commands)
        #     t3_add_custom_commands(${exe_file})
        # endif()

        t3_add_target(${target_name})

        endsection()
    endfunction(t3_add_os_executable)
endif()

endsection()