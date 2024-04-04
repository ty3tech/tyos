cmake_minimum_required(VERSION 3.13)

log("************** T3/SRC ******************")
if (NOT DEFINED HAL_TARGET)
    message(FATAL_ERROR "no HAL target configured, build cannot continue")
endif()


t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})

# t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} hal)
t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} core)
t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} io)
t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} audio)

if (COMMAND t3_pre_hal_lib)
    t3_pre_hal_lib()
endif()

log("importing HAL dir:")
log("    ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}")
t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} ${HAL_TARGET})

if (COMMAND t3_post_hal_lib)
    t3_post_hal_lib()
endif()

t3_promote_common_scope_vars()
