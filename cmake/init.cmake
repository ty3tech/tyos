if (NOT TARGET __t3_init_marker)
    add_library(__t3_init_marker INTERFACE)

    set(CMAKE_VERSION 3.22)
    cmake_minimum_required(VERSION ${CMAKE_VERSION})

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
        include(${T3_CMAKE_PATH}/stm32/stm32_init.cmake)
        stm_select_board(${HAL_BOARD})
        t3_init_toolchain()
    elseif("${HAL_TARGET}" STREQUAL "rp2")
        include(${T3_CMAKE_PATH}/rp2/rp2_init.cmake)
    elseif("${HAL_TARGET}" STREQUAL "avr")

    else()
        error("unknown or undefined platform: ${HAL_TARGET}")
    endif()

    endsection()
endif()