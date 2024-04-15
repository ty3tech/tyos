beginsection("STM32F1xx_TOOLCHAIN")

set(TARGET_FLAGS "-mthumb -mcpu=cortex-m3 ")

# set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${TARGET_FLAGS}")
# set(CMAKE_C_FLAGS "${TARGET_FLAGS}")
set(CMAKE_C_FLAGS "${TARGET_FLAGS} -Wall -Wextra -Wpedantic -fdata-sections -ffunction-sections")
if(CMAKE_BUILD_TYPE MATCHES Debug)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0 -g3")
endif()
if(CMAKE_BUILD_TYPE MATCHES Release)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Os -g0")
endif()

set(CMAKE_ASM_FLAGS "${CMAKE_C_FLAGS} -x assembler-with-cpp -MMD -MP")
set(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -fno-rtti -fno-exceptions -fno-threadsafe-statics")


set(CMAKE_C_LINK_FLAGS "${TARGET_FLAGS}")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -T ${STM_LINKER_FILE}")
# set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -mthumb")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} --specs=nano.specs")
# add_definitions("-DSEMIHOSTING")
# set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -lc -lrdimon --specs=rdimon.specs")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,-Map=${STM_MAP_FILE} -Wl,--gc-sections")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--start-group -lc -lm -Wl,--end-group")
set(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--print-memory-usage")

set(CMAKE_CXX_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} -Wl,--start-group -lstdc++ -lsupc++ -Wl,--end-group")


t3_register_common_scope_var(STM_LINKER_FILE)
var(CMAKE_C_LINK_FLAGS)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
# enable_language(C ASM)

log("TARGET_FLAGS: ${TARGET_FLAGS}")
log("CMAKE_C_FLAGS: ${CMAKE_C_FLAGS}")
log("CMAKE_C_LINK_FLAGS: ${CMAKE_C_LINK_FLAGS}")
log("CMAKE_CXX_LINK_FLAGS: ${CMAKE_CXX_LINK_FLAGS}")


set(STM_SDK_SUFFIX xb)

# set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
# set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
# set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)


endsection()