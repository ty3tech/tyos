t3_add_library(t3_core
    ${CMAKE_CURRENT_LIST_DIR}/core.c
    ${CMAKE_CURRENT_LIST_DIR}/math.c
    ${CMAKE_CURRENT_LIST_DIR}/plot.c
    ${CMAKE_CURRENT_LIST_DIR}/rand.c
    ${CMAKE_CURRENT_LIST_DIR}/hash.c
    ${CMAKE_CURRENT_LIST_DIR}/log.c
    ${CMAKE_CURRENT_LIST_DIR}/time.c
    ${CMAKE_CURRENT_LIST_DIR}/events.c
)

t3_configure_target(t3_core)

t3_target_link_libraries(t3_core 
    t3_config
    t3_hal
)

# pack(src_list
#     ${CMAKE_CURRENT_LIST_DIR}/core.c
#     ${CMAKE_CURRENT_LIST_DIR}/math.c
#     ${CMAKE_CURRENT_LIST_DIR}/plot.c
#     ${CMAKE_CURRENT_LIST_DIR}/rand.c
#     ${CMAKE_CURRENT_LIST_DIR}/hash.c
#     ${CMAKE_CURRENT_LIST_DIR}/log.c
#     ${CMAKE_CURRENT_LIST_DIR}/time.c
#     ${CMAKE_CURRENT_LIST_DIR}/events.c
# )

# pack(lib_list
# )

# t3_add_impl_library(t3_core ${src_list})

# t3_mirrored_target_link_libraries(t3_core INTERFACE t3_config)
