begin_section("STM32F7xx_TOOLCHAIN")

set(TARGET_FLAGS "-mcpu=cortex-m7 ")

##### COMPILER OPTIONS
# Uncomment for software floating point calculation
set(FPU_FLAGS "-mfloat-abi=hard")

# MCU specific flags
# set(TARGET_FLAGS "-mcpu=cortex-m${STM_CORE} -mfpu=fpv5-sp-d16 -mfloat-abi=soft ")
set(TARGET_FLAGS " -mfpu=fpv5-sp-d16 -mfloat-abi=hard ")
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


set(STM_SDK_SUFFIX xx)


set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
enable_language(C ASM)

log("TARGET_FLAGS: ${TARGET_FLAGS}")
log("CMAKE_C_FLAGS: ${CMAKE_C_FLAGS}")
log("CMAKE_C_LINK_FLAGS: ${CMAKE_C_LINK_FLAGS}")
log("CMAKE_CXX_LINK_FLAGS: ${CMAKE_CXX_LINK_FLAGS}")

end_section()