begin_section("PORTS")

set(PORT_DIR ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET})


# if (DEFINED HAL_TARGET)
#     log("HAL target: ${HAL_TARGET}")
#     log("importing HAL libraries...")
#     include(cmake/${HAL_TARGET}/${HAL_TARGET}_init.cmake)
# else()
#     error("HAL_TARGET not specified!")
# endif()

# set_log_tag("T3")
# log("importing HAL caps files")

if (COMMAND ${HAL_TARGET}_include_hal_caps)
    # platform can define it's own routine for including caps files
    log("calling platform specific get_hal_caps")
    invoke(${HAL_TARGET}_include_hal_caps)
else()
    # by default look for a caps file by convention
    log("looking for default hal_caps")
    t3_include_hal_caps(
        ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/${HAL_TARGET}_caps.cmake
        ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/boards/${HAL_BOARD}_caps.cmake
    )
endif()


if (EXISTS ${PORT_DIR})
    if (COMMAND t3_pre_hal_lib)
        log("executing pre-port function")
        t3_pre_hal_lib()
    endif()

    log("importing PORT dir: ${PORT_DIR}")
    t3_add_subdirectory(${PORT_DIR})

    if (COMMAND t3_post_hal_lib)
        log("executing post-port function")
        t3_post_hal_lib()
    endif()
else()
    error("unable to locate port dir: ${PORT_DIR}")
endif()

end_section()
