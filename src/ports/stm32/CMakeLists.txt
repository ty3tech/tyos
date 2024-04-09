begin_section("PORTS_STM32")

# https://community.st.com/t5/stm32-mcus-products/h755zi-selected-processor-does-not-support-isb-0xf-in-arm-mode/td-p/276906


# overrides for targeting functions
# macro(t3_target_link_libraries target_name)
#     log("LINKING TARGET: ${target_name}")
#     set(ELF_NAME ${target_name}.elf)
#     if (TARGET ${ELF_NAME})
#         foreach(lib ${ARGN})
#             target_link_libraries(
#                 ${ELF_NAME}
#                 ${DEF_SCOPE}
#                 ${lib})
#         endforeach(lib ${ARGN})
#     elseif (TARGET ${target_name})
#         foreach(lib ${ARGN})
#             target_link_libraries(
#                 ${target_name}
#                 ${DEF_SCOPE}
#                 ${lib})
#         endforeach(lib ${ARGN})
#     else()
#         warn("unable to find link target: ${target_name}")
#     endif()
# endmacro()


# macro(t3_add_library target_name)
#     add_library(${target_name} STATIC ${ARGN})
# endmacro(t3_add_library)


macro(t3_add_executable target_name)
    header("BUILDING EXECUTABLE: ${target_name}")
    log("creating STM32 executable: ${target_name}")

    t3_add_target(${target_name})

    set(ELF_NAME ${target_name}.elf)
    set(EXE_NAME ${target_name})

    # dump_env_variables()
    # dump_scope_variables()

    t3_init_toolchain()
    var(CMAKE_C_LINK_FLAGS)

    # Make sure everything is compiled for the application
    # add_executable(${EXE_NAME} ${ARGN} ${STM_LINKER_FILE})
    add_executable(${EXE_NAME} ${ARGN})
    
    # t3_configure_target(${EXE_NAME})

    # set(MAP_FILE ${PROJECT_BINARY_DIR}/${target_name}.map)

    # set(CMAKE_EXE_LINKER_FLAGS
    #         "${CMAKE_EXE_LINKER_FLAGS_INIT} ${CMAKE_EXE_LINKER_FLAGS} -Map=$MAP_FILE")
    #         # "${CMAKE_EXE_LINKER_FLAGS} -Wl, -Map=$MAP_FILE")
    
    # log("CMAKE_EXE_LINKER_FLAGS: ${CMAKE_EXE_LINKER_FLAGS}")
            
    SET_TARGET_PROPERTIES(${EXE_NAME} PROPERTIES LINKER_LANGUAGE C)
    
    set(ELF_FILE ${PROJECT_BINARY_DIR}/${ELF_NAME})
    set(HEX_FILE ${PROJECT_BINARY_DIR}/${target_name}.hex)
    set(BIN_FILE ${PROJECT_BINARY_DIR}/${target_name}.obj)
    set(LST_FILE ${PROJECT_BINARY_DIR}/${target_name}.lst)
    set(BIN_FILE ${PROJECT_BINARY_DIR}/${target_name}.bin)

    add_custom_command(
        OUTPUT ${BIN_FILE}
        COMMAND ${CMAKE_OBJCOPY} -O binary ${ELF_FILE} ${BIN_FILE}
        MAIN_DEPENDENCY ${target_name}
        COMMENT "Building bin file: ${BIN_FILE}"
        )
    
    add_custom_command(
        OUTPUT ${LST_FILE}
        COMMAND
            ${CMAKE_OBJDUMP} -h -S ${ELF_FILE} > ${LST_FILE}
        DEPENDS ${ELF_FILE}
    )
    
    # add_custom_command(TARGET ${ELF_NAME} POST_BUILD
    add_custom_command(
        OUTPUT ${HEX_FILE}
        COMMAND 
            ${CMAKE_OBJCOPY} -j .text -j .data -O ihex ${PROJECT_BINARY_DIR}/${ELF_NAME} ${HEX_FILE}
        # COMMAND ${CMAKE_OBJCOPY} -j .text -j .data -O ihex "${PROJECT_BINARY_DIR}/${ELF_NAME}" "${BIN_FILE}"
        DEPENDS ${ELF_FILE}
        COMMENT "Building hex file: ${HEX_FILE}"
        )
    
    log("finished building executable: ${target_name}")
endmacro()

stm32_get_part_number(BOARD_DEF 6)
string(TOUPPER ${BOARD_DEF} BOARD_DEF)
t3_add_hal_caps(${BOARD_DEF})
t3_add_defs(STM32 ${BOARD_DEF})

set(HAL_SDK ${CMAKE_CURRENT_LIST_DIR}/sdk)
set(ARM_SDK ${CMAKE_CURRENT_LIST_DIR}/../arm/sdk)

t3_register_common_scope_var(HAL_SDK)

t3_init_toolchain()

t3_add_subdirectory(sdk)
t3_add_subdirectory(src)


end_section()
