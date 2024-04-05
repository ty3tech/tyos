
t3_add_os_module(core)
t3_add_os_module(math)
t3_add_os_module(events)
t3_add_os_module(time)
t3_add_os_module(log)
t3_add_os_module(rand)
t3_add_os_module(plot)
t3_add_os_library(core)

include(deps.cmake)




# t3_add_library(t3_core
#     ${CMAKE_CURRENT_LIST_DIR}/core.c
#     ${CMAKE_CURRENT_LIST_DIR}/math.c
#     ${CMAKE_CURRENT_LIST_DIR}/plot.c
#     ${CMAKE_CURRENT_LIST_DIR}/rand.c
#     ${CMAKE_CURRENT_LIST_DIR}/hash.c
#     ${CMAKE_CURRENT_LIST_DIR}/log.c
#     ${CMAKE_CURRENT_LIST_DIR}/time.c
#     ${CMAKE_CURRENT_LIST_DIR}/events.c
# )

# t3_add_library(t3_core)

# log("searching for mods in: ${CMAKE_CURRENT_LIST_DIR}/*.c")
# file(GLOB files ${CMAKE_CURRENT_LIST_DIR}/*.c)
# foreach(mod ${files})
#     string(REPLACE "${CMAKE_CURRENT_LIST_DIR}/" "" mod ${mod})
#     string(REPLACE ".c" "" mod ${mod})
#     log("creating lib: t3_core_${mod}")
#     target_sources(t3_core PUBLIC ${mod}.c)
#     t3_add_library(t3_core_${mod} core.c ${mod}.c)
# endforeach()

# t3_configure_target(t3_core)

# t3_target_link_libraries(t3_core 
#     # t3_config
#     t3_hal
# )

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
