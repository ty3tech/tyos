begin_section("T3_OS")

macro(t3_add_os_module mod_name)
    get_filename_component(lib_name ${CMAKE_CURRENT_LIST_DIR} NAME)
    log("creating OS MOD: ${mod_name}")
    set(mod_src ${CMAKE_CURRENT_LIST_DIR}/${mod_name}.c)

    log("including source file: ${mod_src}")
    t3_add_library("t3_${lib_name}_${mod_name}" ${mod_src})
    list(APPEND LIB_SRC ${mod_src})
endmacro()

macro(t3_add_os_library lib_name)
    log("creating OS LIB: ${lib_name}")
    t3_add_library("t3_${lib_name}" ${LIB_SRC})
endmacro()

t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})

# add_subdirectory(hal)
# t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} hal)

add_subdirectory(hal)
add_subdirectory(core)
add_subdirectory(io)
add_subdirectory(audio)

# t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} hal)
# t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} core)
# t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} io)
# t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} audio)

end_section()
