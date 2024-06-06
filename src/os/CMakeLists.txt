beginsection("T3_OS")

t3_add_include_paths(${CMAKE_CURRENT_LIST_DIR})

include(${CMAKE_CURRENT_LIST_DIR}/os_caps.cmake)

macro(t3_add_os_module mod_name)
    # get_filename_component(lib_name ${CMAKE_CURRENT_LIST_DIR} NAME)
    # log("creating OS MOD: ${mod_name}")
    # set(mod_src ${CMAKE_CURRENT_LIST_DIR}/${mod_name}.c)

    # log("including source file: ${mod_src}")
    # t3_add_library("t3_${lib_name}_${mod_name}" ${mod_src})
    # list(APPEND LIB_SRC ${mod_src})
endmacro()

macro(t3_add_os_library lib_name)
    log("creating OS LIB: ${lib_name}")
    file(GLOB files ${CMAKE_CURRENT_LIST_DIR}/*.c)

    t3_add_library(t3_${lib_name}
        ${files}
    )

    # t3_add_library("t3_${lib_name}" ${LIB_SRC})
endmacro()

t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})

include(${CMAKE_CURRENT_LIST_DIR}/os_caps.cmake)


add_subdirectory(hal)
add_subdirectory(core)
add_subdirectory(io)
add_subdirectory(audio)
add_subdirectory(sys)
add_subdirectory(net)
add_subdirectory(gui)


endsection()
