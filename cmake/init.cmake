
if (NOT DEFINED T3_CMAKE_PATH)
    set(T3_CMAKE_PATH ${CMAKE_CURRENT_LIST_DIR})
endif()

include(${T3_CMAKE_PATH}/utils.cmake)

include(${CMAKE_CURRENT_LIST_DIR}/config.cmake)


beginsection("TOOLCHAIN_INIT")

if (NOT DEFINED CMAKE_MAKE_PROGRAM)
    if (CMAKE_GENERATOR MATCHES "Ninja")
        # Force update the program to allow updating the ninja version
        # Don't worry about bad builds
        # Ninja handles this update by starting over. Here is the error message ninja gave from
        # upgrading from version 1.7 -> 1.10
        # "ninja: warning: bad deps log signature or version; starting over"
        # This is why ninja is fantastic
        set(CMAKE_MAKE_PROGRAM "ninja" CACHE FILEPATH "" FORCE)
    endif()
endif()

t3_find_var(HAL_BOARD)
t3_find_var(HAL_TARGET)

if (NOT DEFINED HAL_BOARD)
    error("HAL_BOARD not specified!")
endif()

string(SUBSTRING "${HAL_BOARD}" 0 3 HAL_TARGET)


if ("${HAL_TARGET}" STREQUAL "stm")
    # TODO: add detection for stm8 vs stm32?
    set(T3_PORT_NAME stm32)
    include(${T3_CMAKE_PATH}/stm32/stm32_init.cmake)
    stm_select_board(${HAL_BOARD})
    t3_init_toolchain()
elseif("${HAL_TARGET}" STREQUAL "rp2")
    set(T3_PORT_NAME rp2)
    # include(${T3_CMAKE_PATH}/rp2/rp2_init.cmake)
elseif("${HAL_TARGET}" STREQUAL "avr")
    set(T3_PORT_NAME avr)
elseif("${HAL_TARGET}" STREQUAL "esp")
    set(T3_PORT_NAME esp32)
else()
    error("unknown or undefined platform: ${HAL_TARGET}")
endif()

if(DEFINED T3_PORT_NAME)
    set(T3_PORT_PATH ${T3_PORTS_PATH}/${T3_PORT_NAME})

    var(T3_PORT_NAME)
    var(T3_PORT_PATH)
    
    if (EXISTS ${T3_PORT_PATH}/${T3_PORT_NAME}_init.cmake)
        include(${T3_PORT_PATH}/${T3_PORT_NAME}_init.cmake)
    else()
        warn("Port init file not found: ${PORT_PATH}/${T3_PORT_NAME}_init.cmake")
    endif()
else()
    error("T3_PORT_NAME not defined!")
endif()


if (COMMAND port_parse_part_num)
    port_parse_part_num(${HAL_BOARD})
else()
    error("port_parse_part_num not defined!")
endif()

endsection()