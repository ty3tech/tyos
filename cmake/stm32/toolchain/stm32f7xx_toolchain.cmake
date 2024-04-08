begin_section("STM32_TOOLCHAIN")

include(${CMAKE_CURRENT_LIST_DIR}/stm32_init.cmake)

set(CMAKE_SYSTEM_NAME               Generic)
set(CMAKE_SYSTEM_PROCESSOR          arm)

set(CMAKE_C_COMPILER_FORCED TRUE)
set(CMAKE_CXX_COMPILER_FORCED TRUE)
set(CMAKE_C_COMPILER_ID GNU)
set(CMAKE_CXX_COMPILER_ID GNU)

set(TOOLCHAIN_PREFIX                ${TOOLCHAIN_BIN_PATH}arm-none-eabi-)

var(TOOLCHAIN_PREFIX)

set(CMAKE_C_COMPILER                ${TOOLCHAIN_PREFIX}gcc)
set(CMAKE_ASM_COMPILER              ${CMAKE_C_COMPILER})
set(CMAKE_CXX_COMPILER              ${TOOLCHAIN_PREFIX}g++)
set(CMAKE_LINKER                    ${TOOLCHAIN_PREFIX}gcc)
set(CMAKE_OBJCOPY                   ${TOOLCHAIN_PREFIX}objcopy)
set(CMAKE_OBJCDUMP                  ${TOOLCHAIN_PREFIX}objdump)
set(CMAKE_SIZE                      ${TOOLCHAIN_PREFIX}size)
set(SIZE                            ${CMAKE_SIZE})
SET(CMAKE_AR                        ${TOOLCHAIN_PREFIX}ar)

set(CMAKE_EXECUTABLE_SUFFIX_ASM     ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_C       ".elf")
set(CMAKE_EXECUTABLE_SUFFIX_CXX     ".elf")


stm32_get_part_number(STM_LINKER_NAME 8 "x")
set(STM_LINKER_FILE "${HAL_SDK}/config/${HAL_BOARD_SERIES}/${STM_LINKER_NAME}_flash.ld")
log("linker_file: ${STM_LINKER_FILE}")


##### COMPILER OPTIONS
# Uncomment for software floating point calculation
set(FPU_FLAGS "-mfloat-abi=hard")

# MCU specific flags
# set(TARGET_FLAGS "-mcpu=cortex-m${STM_CORE} -mfpu=fpv5-sp-d16 -mfloat-abi=soft ")
set(TARGET_FLAGS "-mcpu=cortex-m${STM_CORE} -mfpu=fpv5-sp-d16 -mfloat-abi=hard ")
# set(TARGET_FLAGS "-mcpu=cortex-m7 -march=armv7e-m ")

set(CMAKE_C_FLAGS "${TARGET_FLAGS}")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Wpedantic -fdata-sections -ffunction-sections")
if(CMAKE_BUILD_TYPE MATCHES Debug)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0 -g3")
endif()
if(CMAKE_BUILD_TYPE MATCHES Release)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Os -g0")
endif()

set(CMAKE_ASM_FLAGS "${CMAKE_C_FLAGS} -x assembler-with-cpp -MMD -MP  ")
set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -fno-rtti -fno-exceptions -fno-threadsafe-statics ")


##### LINKER OPTIONS
set(CMAKE_C_LINK_FLAGS "${TARGET_FLAGS}")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -T \"${STM_LINKER_FILE}\"")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} --specs=nano.specs")
# set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} --specs=nosys.specs ")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,-Map=${CMAKE_PROJECT_NAME}.map -Wl,--gc-sections ")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--start-group -lc -lm -Wl,--end-group ")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--print-memory-usage ")

set(CMAKE_CXX_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--start-group -lstdc++ -lsupc++ -Wl,--end-group ")
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

SET(CMAKE_CXX_FLAGS_INIT "${COMMON_FLAGS} -std=c++11 ")
SET(CMAKE_C_FLAGS_INIT "${COMMON_FLAGS} -std=gnu11 ")

# SET(CMAKE_EXE_LINKER_FLAGS_INIT "-Wl,-gc-sections,--print-memory-usage -T ${STM_LINKER_FILE} ")

# set(CMAKE_LIBRARY_PATH "LIB=/usr/local/arm/lib;/usr/local/arm/arm-none-eabi/lib")

t3_register_common_scope_var(STM_LINKER_FILE)
var(CMAKE_C_LINK_FLAGS)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
enable_language(C ASM)

log("TARGET_FLAGS: ${TARGET_FLAGS}")
log("CMAKE_C_FLAGS: ${CMAKE_C_FLAGS}")
log("CMAKE_C_LINK_FLAGS: ${CMAKE_C_LINK_FLAGS}")
log("CMAKE_CXX_LINK_FLAGS: ${CMAKE_CXX_LINK_FLAGS}")

end_section()