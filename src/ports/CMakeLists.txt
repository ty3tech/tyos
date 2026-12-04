beginsection("PORTS")

if (NOT DEFINED HAL_TARGET)
    error("HAL_TARGET not specified!")
endif()

if (NOT DEFINED T3_PORT_PATH)
    var(T3_PORT_PATH ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET})
endif()

if (NOT EXISTS ${T3_PORT_PATH})
    error("unable to locate port dir: ${T3_PORT_PATH}")
    return()
endif()


# this functionality has moved to the parent level so caps can be pulled in before
# any other modules are loaded

# info("importing HAL caps files")
# port_invoke(include_hal_caps)

# if (NOT ${OUT_INVOKE_SUCCESS})
#     # if not specified, by default look for a caps file by convention
#     info("looking for default hal_caps")

#     # caps files are self-cascading, meaning each higher level caps should include it's
#     # base caps file(s), which can include it's base file(s), etc.
#     # e.g. esp32_s3_wroom_1_N16R8 -> esp32_s3_wroom_1 -> esp32_s3_wroom -> esp32_s3 -> esp32

#     # therefore, we first look for the highest level caps file and let it cascade down
#     # default to the HAL_TARGET name if no other caps are found

#     # TODO: should we break down part number and look upwards for a caps file from here?
#     # i.e. esp32_s3_wroom_1_N16R8, esp32_s3_wroom_1, esp32_s3_wroom, esp32_s3, esp32...
#     if (EXISTS ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/caps/${HAL_BOARD}.cmake)
#         t3_include_hal_caps(${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/caps/${HAL_BOARD}.cmake)
#     elseif (EXISTS ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/caps/${HAL_TARGET}.cmake)
#         t3_include_hal_caps(${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/caps/${HAL_TARGET}.cmake)
#     else()
#         error("no hal_caps found for ${HAL_TARGET}")
#     endif()
# endif()

# if (COMMAND ${HAL_TARGET}_include_hal_caps)
#     # platform can define it's own routine for including caps files
#     info("calling platform specific get_hal_caps")
#     invoke(${HAL_TARGET}_include_hal_caps)
# else()
#     # by default look for a caps file by convention
#     info("looking for default hal_caps")
#     # TODO: bread down part number and look upwards for a caps file until we find one
#     # i.e. esp32_s3_wroom_1_N16R8, esp32_s3_wroom_1, esp32_s3_wroom, esp32_s3, esp32...
#     t3_include_hal_caps(
#         ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/${HAL_TARGET}_caps.cmake
#         ${CMAKE_CURRENT_LIST_DIR}/${HAL_TARGET}/boards/${HAL_BOARD}_caps.cmake
#     )
# endif()



port_invoke(pre_hal_lib)

# configs are now handled in the gen_config tool and combined into a single config.h

# if (EXISTS ${T3_PORT_PATH}/inc)
#     t3_add_include_paths(${T3_PORT_PATH}/inc)

#     if (EXISTS ${T3_PORT_PATH}/inc/t3_${HAL_TARGET}.h)
#         t3_add_board_specs("HAL_SYS_INCLUDE=\"t3_${HAL_TARGET}.h\"")
#         info("found HAL_SYS_INCLUDE t3_${HAL_TARGET}.h in port dir")
#     else()
#         warn("no t3_${HAL_TARGET}.h found in port dir")
#     endif()
# endif()

# if (DEFINED PORT_CONFIG_PATH AND EXISTS ${PORT_CONFIG_PATH})
#     # first look for an explicitely defined port config path
#     info("importing PORT_CONFIG dir: ${PORT_CONFIG_PATH}")
#     t3_add_board_specs("PORT_CONFIG_INCLUDE=\"t3/${HAL_TARGET}/config.h\"")
#     # t3_add_include_paths(${PORT_CONFIG_PATH})
# elseif (EXISTS ${T3_PORT_PATH}/src/inc/t3/${HAL_TARGET}/config.h)
#     # else look for a config.h in the typical location
#     t3_add_board_specs("PORT_CONFIG_INCLUDE=\"t3/${HAL_TARGET}/config.h\"")
#     info("found PORT_CONFIG_INCLUDE t3_${HAL_TARGET}.h in port dir")
# else()
#     warn("no config.h found in port dir")
# endif()


if ("${HAL_CPU}" STREQUAL "arm")
    t3_add_subdirectory(${T3_PORTS_PATH}/arm)
endif()

info("importing PORT dir: ${T3_PORT_PATH}")
t3_add_subdirectory(${T3_PORT_PATH})

port_invoke(post_hal_lib)


endsection()
