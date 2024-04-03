set(ENV{LOG_TAG} "STM32")
log("initializing stm32 platform")

# https://community.st.com/t5/stm32-mcus-products/h755zi-selected-processor-does-not-support-isb-0xf-in-arm-mode/td-p/276906


function(stm_get_part_number output_var token_count)
    set(temp_var "")

    if (token_count GREATER 0)
        string(APPEND temp_var "${HAL_TARGET}")
    endif()
    if (token_count GREATER 1)
        string(APPEND temp_var "${STM_FAMILY}")
    endif()
    if (token_count GREATER 2)
        string(APPEND temp_var "${STM_TYPE}")
    endif()
    if (token_count GREATER 3)
        string(APPEND temp_var "${STM_CORE}")
    endif()
    if (token_count GREATER 4)
        string(APPEND temp_var "${STM_LINE}")
    endif()
    if (token_count GREATER 5)
        string(APPEND temp_var "${STM_PINCOUNT}")
    endif()
    if (token_count GREATER 6)
        string(APPEND temp_var "${STM_MEMSIZE}")
    endif()
    if (token_count GREATER 7)
        string(APPEND temp_var "${STM_PACKAGE}")
    endif()
    if (token_count GREATER 8)
        string(APPEND temp_var "${STM_TEMPRANGE}")
    endif()

    if (ARGN)
        string(APPEND temp_var "${ARGN}")
    endif()

    set(${output_var} ${temp_var} PARENT_SCOPE)
endfunction()

function(stm_include_hal_caps)
    t3_add_hal_caps(
        ${T3_HAL_PATH}/boards/${HAL_BOARD}_caps.cmake
        ${T3_HAL_PATH}/boards/${HAL_BOARD_SERIES}_caps.cmake
    )
endfunction()


set(HAL_SDK ${SDK_PATH}/stm32)
set(ARM_SDK ${SDK_PATH}/arm)

stm_get_part_number(HAL_BOARD_SERIES 4 "xx")
stm_get_part_number(HAL_BOARD 9)

log("HAL_BOARD: ${HAL_BOARD}")
log("HAL_BOARD_SERIES: ${HAL_BOARD_SERIES}")

stm_get_part_number(STM_LINKER_NAME 8 "x")
set(STM_LINKER_FILE "${HAL_SDK}/config/${HAL_BOARD_SERIES}/${STM_LINKER_NAME}_flash.ld")
log("linker_file: ${STM_LINKER_FILE}")


## Configure compiler/linker
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_SYSTEM_NAME               Generic)
set(CMAKE_SYSTEM_PROCESSOR          arm)

set(CMAKE_C_COMPILER_FORCED TRUE)
set(CMAKE_CXX_COMPILER_FORCED TRUE)
set(CMAKE_C_COMPILER_ID GNU)
set(CMAKE_CXX_COMPILER_ID GNU)

# Some default GCC settings
# arm-none-eabi- must be part of path environment
set(TOOLCHAIN_PREFIX                arm-none-eabi-)

# set(CMAKE_C_COMPILER   "${TOOLCHAIN_ROOT}/${TRIPLE}-gcc${OS_SUFFIX}"     CACHE PATH "gcc-avr"     FORCE)
set(CMAKE_C_COMPILER                ${TOOLCHAIN_PREFIX}gcc)
# set(CMAKE_C_COMPILER                ${TOOLCHAIN_PREFIX}gcc)
set(CMAKE_ASM_COMPILER              ${CMAKE_C_COMPILER})
set(CMAKE_CXX_COMPILER              ${TOOLCHAIN_PREFIX}g++)
set(CMAKE_LINKER                    ${TOOLCHAIN_PREFIX}g++)
set(CMAKE_OBJCOPY                   ${TOOLCHAIN_PREFIX}objcopy)
set(CMAKE_OBJCDUMP                  ${TOOLCHAIN_PREFIX}objdump)
set(CMAKE_SIZE                      ${TOOLCHAIN_PREFIX}size)
set(SIZE                            ${CMAKE_SIZE})
SET(CMAKE_AR                        ${TOOLCHAIN_PREFIX}ar)

set(CMAKE_EXECUTABLE_SUFFIX_ASM     ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_C       ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_CXX     ".elf")


# Uncomment for software floating point calculation
#SET(FPU_FLAGS "-mfloat-abi=soft")

# MCU specific flags
set(TARGET_FLAGS "-mcpu=cortex-m${STM_CORE} -mfpu=fpv5-sp-d16 -mfloat-abi=hard ")

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${TARGET_FLAGS}")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Wpedantic -fdata-sections -ffunction-sections")
if(CMAKE_BUILD_TYPE MATCHES Debug)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0 -g3")
endif()
if(CMAKE_BUILD_TYPE MATCHES Release)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Os -g0")
endif()

set(CMAKE_ASM_FLAGS "${CMAKE_C_FLAGS} -x assembler-with-cpp -MMD -MP")
set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -fno-rtti -fno-exceptions -fno-threadsafe-statics")

set(CMAKE_C_LINK_FLAGS "${TARGET_FLAGS}")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -T \"${STM_LINKER_FILE}\"")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} --specs=nano.specs")
# set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} --specs=nosys.specs")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,-Map=${CMAKE_PROJECT_NAME}.map -Wl,--gc-sections")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--start-group -lc -lm -Wl,--end-group")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--print-memory-usage")

set(CMAKE_CXX_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--start-group -lstdc++ -lsupc++ -Wl,--end-group")
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

SET(CMAKE_CXX_FLAGS_INIT "${COMMON_FLAGS} -std=c++11")
SET(CMAKE_C_FLAGS_INIT "${COMMON_FLAGS} -std=gnu11")

SET(CMAKE_EXE_LINKER_FLAGS_INIT "-Wl,-gc-sections,--print-memory-usage -T ${STM_LINKER_FILE}")

log("TARGET_FLAGS: ${TARGET_FLAGS}")
log("CMAKE_C_FLAGS: ${CMAKE_C_FLAGS}")
log("CMAKE_C_LINK_FLAGS: ${CMAKE_C_LINK_FLAGS}")
log("CMAKE_CXX_LINK_FLAGS: ${CMAKE_CXX_LINK_FLAGS}")

include(${CMAKE_CURRENT_LIST_DIR}/stm32_sdk.cmake)


# Macro for adding precompiled libraries
macro(t3_target_link_libraries target_name)
    if (TARGET ${target_name}-${AVR_MCU}.elf)
        # set(target_name ${target_name}-${AVR_MCU}.elf)
        foreach(lib ${ARGN})
            target_link_libraries(
                ${target_name}-${AVR_MCU}.elf
                PUBLIC
                ${lib})
        endforeach(lib ${ARGN})
    elseif (TARGET ${target_name})
        foreach(lib ${ARGN})
            target_link_libraries(
                ${target_name}
                PUBLIC
                ${lib})
        endforeach(lib ${ARGN})
    endif()
endmacro()



macro(t3_add_library target_name)
#    add_library(${target_name}_headers INTERFACE)
#    target_include_directories(${target_name}_headers INTERFACE ${CMAKE_CURRENT_LIST_DIR}/include)

   add_library(${target_name} STATIC ${ARGN})
#    target_link_libraries(${target_name}_headers INTERFACE)
#    target_include_directories(${target_name} PUBLIC ${CMAKE_CURRENT_LIST_DIR}/include)
endmacro(t3_add_library)


macro(t3_add_executable target_name)
    log("************** BUILDING EXECUTABLE ******************")
    log("creating STM32 executable: ${target_name}")
    # add_executable(${target_name}.elf ${ARGN})

    set(ELF_NAME ${target_name}.elf)

    # Make sure everything is compiled for the application
    add_executable(${ELF_NAME} ${ARGN} ${STM_LINKER_FILE})
    
    t3_configure_target(${ELF_NAME})

    # set(CMAKE_EXE_LINKER_FLAGS
    #         "${CMAKE_EXE_LINKER_FLAGS} -Wl, -Map=\"${PROJECT_BINARY_DIR}/src/${target_name}.map\"")
    #         "${CMAKE_EXE_LINKER_FLAGS} -Wl")
    
    log("CMAKE_EXE_LINKER_FLAGS: ${CMAKE_EXE_LINKER_FLAGS}")
            
    SET_TARGET_PROPERTIES(${ELF_NAME} PROPERTIES LINKER_LANGUAGE C)
    
    set(ELF_FILE ${PROJECT_BINARY_DIR}/${ELF_NAME})
    set(HEX_FILE ${PROJECT_BINARY_DIR}/${target_name}.hex)
    set(BIN_FILE ${PROJECT_BINARY_DIR}/${target_name}.obj)
    set(LST_FILE ${PROJECT_BINARY_DIR}/${target_name}.lst)

    add_custom_command(
        OUTPUT ${LST_FILE}
        COMMAND
            ${CMAKE_OBJDUMP} -h -S ${ELF_FILE} > ${LST_FILE}
        DEPENDS ${ELF_FILE}
    )
    
        # create hex file
    # add_custom_command(
    #     OUTPUT ${hex_file}
    #     COMMAND
    #         ${CMAKE_OBJCOPY} -j .text -j .data -O ihex ${elf_file} ${hex_file}
    #     DEPENDS ${elf_file}
    # )
    
    # add_custom_command(TARGET ${ELF_NAME} POST_BUILD
    add_custom_command(
        OUTPUT ${HEX_FILE}
        COMMAND 
            ${CMAKE_OBJCOPY} -j .text -j .data -O ihex ${PROJECT_BINARY_DIR}/${ELF_NAME} ${HEX_FILE}
        # COMMAND ${CMAKE_OBJCOPY} -j .text -j .data -O ihex "${PROJECT_BINARY_DIR}/${ELF_NAME}" "${BIN_FILE}"
        DEPENDS ${ELF_FILE}
        COMMENT "Building ${HEX_FILE}"
        )
    
    log("finished building executable: ${target_name}")
endmacro()

log("finished initializing STM32")