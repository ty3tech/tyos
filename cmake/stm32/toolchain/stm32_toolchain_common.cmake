beginsection("STM32_TOOLCHAIN_COMMON")

var(TOOLCHAIN_BIN_PATH "/usr/local/arm/bin/")

set(CMAKE_SYSTEM_NAME               Generic)
set(CMAKE_SYSTEM_PROCESSOR          arm)

set(CMAKE_C_COMPILER_FORCED TRUE)
set(CMAKE_CXX_COMPILER_FORCED TRUE)
set(CMAKE_C_COMPILER_ID GNU)
set(CMAKE_CXX_COMPILER_ID GNU)

set(TOOLCHAIN_PREFIX                ${TOOLCHAIN_PATH}arm-none-eabi-)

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
set(STM_LINKER_FILE "${STM_SDK_PATH}/config/${STM_BOARD_SERIES}/${STM_LINKER_NAME}_flash.ld")
set(STM_MAP_FILE "${CMAKE_PROJECT_NAME}.map")
# set(STM_MAP_FILE "${CMAKE_BINARY_DIR}/${CMAKE_PROJECT_NAME}.map")
var(STM_LINKER_FILE)
var(STM_MAP_FILE)


endsection()