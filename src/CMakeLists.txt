log("creating t3 libraries")

log("creating t3_config lib")
add_library(t3_config INTERFACE)

if (HAL_TARGET)
    log("HAL target: ${HAL_TARGET}, importing config dir:")
    log("    ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/config")
    target_include_directories(t3_config INTERFACE ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/config)
else()
# load generic implementations of anything?
    log("WARNING: no HAL target configured, build may unstable")
endif()

t3_add_subdirectory(core)
t3_add_subdirectory(hal)
t3_add_subdirectory(io)
t3_add_subdirectory(audio)
t3_add_subdirectory(pico)

t3_promote_common_scope_vars()
