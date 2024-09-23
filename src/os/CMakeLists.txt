beginsection("T3_OS")

macro(t3_add_os_library lib_name)
    log("creating OS LIB: ${lib_name}")
    file(GLOB files ${CMAKE_CURRENT_LIST_DIR}/*.c)

    t3_add_library(t3_${lib_name}
        ${files}
    )

    # t3_add_library("t3_${lib_name}" ${LIB_SRC})
endmacro()


log("adding OS include path: ${CMAKE_CURRENT_LIST_DIR}")
t3_add_include_paths(${CMAKE_CURRENT_LIST_DIR})

log("importing caps file: ${CMAKE_CURRENT_LIST_DIR}/caps.cmake")
include(${CMAKE_CURRENT_LIST_DIR}/caps.cmake)

t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})


add_subdirectory(hal)
add_subdirectory(core)
add_subdirectory(io)
add_subdirectory(ic)
add_subdirectory(audio)
add_subdirectory(sys)
add_subdirectory(net)
add_subdirectory(gui)

# create main executable
t3_add_os_executable(${T3_EXE_LIB_NAME}
    main.c
)

t3_target_link_libraries(${T3_EXE_LIB_NAME} PRIVATE
    t3_common
    t3_hal
    ${HAL_LIB_NAME}
    t3_core
    t3_io
    t3_sys
    t3_ic
)


endsection()
