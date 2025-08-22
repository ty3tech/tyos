
function(t3_add_os_executable target)
    beginsection("OS_EXE")

    if (NOT TARGET ${target})
        if(${T3_STATIC_LIB})
            info("creating static lib exe ${target}")
            t3_add_library(${target} FORCE SCOPE STATIC SOURCES ${ARGN})
            set_target_properties(${target} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/${target}")
        else()
            info("creating exe ${target}")
            if(NOT ARGN)
                error("No source files given for ${target}.")
            endif(NOT ARGN)
            add_executable(${target} ${ARGN})
        endif()
    endif()

    global_read(env_sources T3_ENV_SOURCES)
    if (DEFINED env_sources)
        target_sources(${target} PRIVATE ${env_sources})
    endif()

    set(PRINT_VARS TRUE)
    info("exe compiler vars:")
    var(CMAKE_C_COMPILER)
    var(CMAKE_CXX_COMPILER)
    var(CMAKE_ASM_COMPILER)
    var(_CMAKE_TOOLCHAIN_PREFIX)

    if (${T3_SEPARATE_LIBS})
        info("linking separate libs with exe")
        t3_target_link_libraries(${T3_EXE_LIB_NAME}
            SCOPE ${EXE_LINK_SCOPE}
            LIBS
            t3_common
            t3_hal
            ${HAL_LIB_NAME}
            t3_core
            t3_io
            t3_sys
            t3_ic
        )
    else()

        # build combined output lib/exe
        beginsection("TYOS_COMBINED_LIB")
        global_read(sources T3_COMBINED_SOURCES)
        global_read(inc_dirs T3_INCLUDE_PATHS)
        global_read(env_sources T3_ENV_SOURCES)

        if (${T3_OUTPUT_SRC})
            info("outputting source file list to ${target}.src")
            file(WRITE ${CMAKE_BINARY_DIR}/${target}.src "${sources}")
            file(WRITE ${CMAKE_BINARY_DIR}/${target}.inc "${inc_dirs}")
        endif()

        info("creating combined lib with sources: \n${sources}\nand include dirs: \n${inc_dirs}")
        if(${T3_STATIC_LIB})
            set(src_scope PUBLIC)
        else()
            set(src_scope PRIVATE)
        endif()
        t3_target_sources(${target} FORCE SRC_SCOPE ${src_scope} SOURCES ${sources})
        t3_target_sources(${target} FORCE SRC_SCOPE ${src_scope} SOURCES ${env_sources})

        t3_target_link_libraries(${target}
            FORCE
            LIBS lvgl::lvgl
        )

        if (${CREATE_HEADERS_LIB})
            t3_create_headers_lib(${target} FORCE INC_SCOPE INTERFACE INC_DIRS ${inc_dirs})
            # t3_configure_target(${OUT_HEADERS_LIB})
            # t3_target_include_directories(${OUT_HEADERS_LIB} FORCE INC_SCOPE ${HEADERS_INC_SCOPE} INC_DIRS ${inc_dirs})
            # t3_target_compile_definitions(${OUT_HEADERS_LIB} FORCE DEF_SCOPE ${HEADERS_DEF_SCOPE} DEFS ${comp_defs})
            t3_target_link_libraries(${target} FORCE LINK_SCOPE ${src_scope} LIBS ${OUT_HEADERS_LIB})
        else()
            t3_target_include_directories(${target} FORCE INC_SCOPE ${src_scope} INC_DIRS ${inc_dirs})
        endif()

        endsection()
    endif()


    
    # if (COMMAND t3_add_custom_commands)
    #     t3_add_custom_commands(${exe_file})
    # endif()

    t3_add_target(${target})

    endsection()
endfunction(t3_add_os_executable)


function(t3_build_exe target)
    # set file names
    beginsection("T3_BUILD_EXE")
    set(elf_file ${target}.elf)
    set(hex_file ${target}.hex)
    set(lst_file ${target}.lst)
    set(map_file ${target}.map)
    set(eeprom_image ${target}-eeprom.hex)

    if(${T3_STATIC_LIB})
        set(exe_file ${target}.a)
    else()
        set(exe_file ${elf_file})
    endif()

    info("exe output file set to: ${exe_file}")
    
    # set (${exe_file}_ELF_TARGET ${elf_file} PARENT_SCOPE)
    # set (${exe_file}_HEX_TARGET ${hex_file} PARENT_SCOPE)
    # set (${exe_file}_LST_TARGET ${lst_file} PARENT_SCOPE)
    # set (${exe_file}_MAP_TARGET ${map_file} PARENT_SCOPE)
    # set (${exe_file}_EEPROM_TARGET ${eeprom_file} PARENT_SCOPE)

    
    # SET_TARGET_PROPERTIES(${target} PROPERTIES LINKER_LANGUAGE C)

    # # TODO: should these be set here? or in toolchain file?
    # set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS}")
    # add_link_options(${CMAKE_C_LINK_FLAGS})


    # set_target_properties(
    #     ${target}
    #     PROPERTIES
    #         COMPILE_FLAGS "${CMAKE_C_FLAGS}"
    #         LINK_FLAGS "${CMAKE_C_LINK_FLAGS}"
    # )

    # add_custom_command(
    #     OUTPUT ${hex_file}
    #     COMMAND
    #         ${CMAKE_TOOLCHAIN_PREFIX}objcopy -j .text -j .data -O ihex ${exe_file} ${hex_file}
    #     COMMAND
    #         ${CMAKE_TOOLCHAIN_PREFIX}size -x ${exe_file}
    #     DEPENDS ${target}
    # )

    # add_custom_command(
    #     OUTPUT ${lst_file}
    #     COMMAND
    #         ${CMAKE_TOOLCHAIN_PREFIX}objdump -d ${exe_file} > ${lst_file}
    #     DEPENDS ${target}
    # )

    # # eeprom
    # add_custom_command(
    #     OUTPUT ${eeprom_image}
    #     COMMAND
    #         ${CMAKE_TOOLCHAIN_PREFIX}objcopy -j .eeprom --set-section-flags=.eeprom=alloc,load
    #             --change-section-lma .eeprom=0 --no-change-warnings
    #             -O ihex ${exe_file} ${eeprom_image}
    #     DEPENDS ${target}
    # )


    # disassemble
    # add_custom_target(
    #     disassemble_${target}
    #     ${CMAKE_TOOLCHAIN_PREFIX}objdump -h -S ${exe_file} > ${target}.lst
    #     DEPENDS ${target}
    # )

    # add_custom_command(TARGET tyos POST_BUILD
    #     COMMAND ${CMAKE_TOOLCHAIN_PREFIX}size ${exe_file}
    # )

    # add_custom_command(TARGET tyos POST_BUILD
    #     COMMAND ${CMAKE_TOOLCHAIN_PREFIX}size ${exe_file} > size.txt
    # )




    endsection()
endfunction()