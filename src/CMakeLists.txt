log("************** T3/SRC ******************")
if (NOT DEFINED HAL_TARGET)
message(FATAL_ERROR "no HAL target configured, build cannot continue")
endif()

# t3_add_subdirectory(${HAL_TARGET}/hal)

# t3_add_library(t3_config
#     ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/hal/hal_config.c
# )
# target_include_directories(t3_config INTERFACE
#     ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/hal/include
# )
# set_target_properties(t3_config PROPERTIES LINKER_LANGUAGE C)


# log("HAL target: $ENV{HAL_TARGET}, importing config dir:")
# log("    ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/config")
# include_directories(${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/config/hal_config.h)
# target_include_directories(t3_config INTERFACE ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/config)

t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})

# t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} hal)
t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} core)
t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} io)
t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} audio)

# t3_add_subdirectory(hal)
# t3_add_subdirectory(core)
# t3_add_subdirectory(io)
# t3_add_subdirectory(audio)

log("importing HAL dir:")
log("    ${CMAKE_CURRENT_LIST_DIR}/$ENV{HAL_TARGET}")
t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} ${HAL_TARGET})

t3_promote_common_scope_vars()
