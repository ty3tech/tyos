if (NOT TARGET _stm32_init_marker)
    add_library(_stm32_init_marker INTERFACE)

    begin_section("INIT_STM32")

    var(STM32_CMAKE_DIR ${CURRENT_SECTION_DIR})

    # https://community.st.com/t5/stm32-mcus-products/h755zi-selected-processor-does-not-support-isb-0xf-in-arm-mode/td-p/276906


    function(stm32_get_part_number output_var token_count)
        set(temp_var "")

        if (token_count GREATER 0)
            string(APPEND temp_var "${STM}")
        endif()
        if (token_count GREATER 1)
            string(APPEND temp_var "${STM_FAMILY}")
        endif()
        if (token_count GREATER 2)
            string(APPEND temp_var "${STM_TYPE}")
        endif()
        if (token_count GREATER 3)
            string(APPEND temp_var "${STM_CORE}")
        endif()
        if (token_count GREATER 4)
            string(APPEND temp_var "${STM_LINE}")
        endif()
        if (token_count GREATER 5)
            string(APPEND temp_var "${STM_PINCOUNT}")
        endif()
        if (token_count GREATER 6)
            string(APPEND temp_var "${STM_MEMSIZE}")
        endif()
        if (token_count GREATER 7)
            string(APPEND temp_var "${STM_PACKAGE}")
        endif()
        if (token_count GREATER 8)
            string(APPEND temp_var "${STM_TEMPRANGE}")
        endif()

        if (ARGN)
            string(APPEND temp_var "${ARGN}")
        endif()

        set(${output_var} ${temp_var} PARENT_SCOPE)
    endfunction()


    macro(stm32_include_hal_caps)
        if (NOT DEFINED T3_HAL_PATH)
            error("T3_HAL_PATH is not defined!")
        endif()

        log("ADDING STM32 HAL_CAPS from: ${T3_HAL_PATH}")
        
        t3_include_hal_caps(
            ${T3_HAL_PATH}/boards/stm32_caps.cmake
            ${T3_HAL_PATH}/boards/${STM_BOARD}_caps.cmake
            ${T3_HAL_PATH}/boards/${STM_BOARD_SERIES}_caps.cmake
        )
    endmacro()


    macro(t3_init_toolchain)
        include(${STM32_CMAKE_DIR}/toolchain/stm32_toolchain_common.cmake)
        include(${STM32_CMAKE_DIR}/toolchain/${STM_BOARD_SERIES}_toolchain.cmake)
    endmacro()


    macro(stm_select_board part_num)
        # stm32f730r8t6
        # set(STM "stm")
        # set(STM_FAMILY "32")
        # set(STM_TYPE "f")
        # set(STM_CORE "7")
        # set(STM_LINE "30")
        # set(STM_PINCOUNT "r")
        # set(STM_MEMSIZE "8")
        # set(STM_PACKAGE "t")
        # set(STM_TEMPRANGE "6")
        # set(HAL_TARGET "${STM}${STM_FAMILY}")

        log("parsing part_num: ${part_num}")
        # TODO: error checking
        string(SUBSTRING ${part_num} 0 3 stm)
        string(SUBSTRING ${part_num} 3 2 family)
        string(SUBSTRING ${part_num} 5 1 type)
        string(SUBSTRING ${part_num} 6 1 core)
        string(SUBSTRING ${part_num} 7 2 line)
        string(SUBSTRING ${part_num} 9 1 pins)
        string(SUBSTRING ${part_num} 10 1 mem)
        string(SUBSTRING ${part_num} 11 1 pkg)
        string(SUBSTRING ${part_num} 12 1 temp)

        set(STM ${stm})
        set(STM_FAMILY ${family})
        set(STM_TYPE ${type})
        set(STM_CORE ${core})
        set(STM_LINE ${line})
        set(STM_PINCOUNT ${pins})
        set(STM_MEMSIZE ${mem})
        set(STM_PACKAGE ${pkg})
        set(STM_TEMPRANGE ${temp})
        set(HAL_TARGET "${STM}${STM_FAMILY}")

        var(STM)
        var(STM_FAMILY)
        var(STM_TYPE)
        var(STM_CORE)
        var(STM_LINE)
        var(STM_PINCOUNT)
        var(STM_MEMSIZE)
        var(STM_PACKAGE)
        var(STM_TEMPRANGE)
        var(HAL_TARGET)

        # this can differ? the stm32f1 series have an xb ending?
        set(STM_SDK_SUFFIX "xx")
        
        stm32_get_part_number(STM_BOARD_SERIES 4 ${STM_SDK_SUFFIX})
        stm32_get_part_number(STM_BOARD 9)
        stm32_get_part_number(HAL_BOARD 9)

        var(HAL_TARGET)
        var(STM_BOARD_SERIES)
        var(STM_BOARD)

        t3_promote_common_scope_vars()
    endmacro()


    # set(CMAKE_C_STANDARD 11)
    # set(CMAKE_CXX_STANDARD 11)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_C_EXTENSIONS ON)

    var(STM_SDK_PATH ${T3_PORTS_PATH}/stm32/sdk PARENT_PATH)
    var(ARM_SDK_PATH ${T3_PORTS_PATH}/arm/sdk PARENT_PATH)

    set(TOOLCHAIN_PATH "/usr/bin/")
    # var(TOOLCHAIN_BIN_PATH "/usr/local/arm/bin/")

    # Validate that STM32CubeMX code is compatible with C standard
    if(CMAKE_C_STANDARD LESS 11)
        error("Generated code requires C11 or higher")
    endif()

    if (NOT DEFINED STM_BOARD_SERIES)
        stm32_get_part_number(STM_BOARD_SERIES 4 "xx")
        log("STM_BOARD_SERIES: ${STM_BOARD_SERIES}")
    endif()
    if (NOT DEFINED STM_BOARD)
        stm32_get_part_number(STM_BOARD 9)
        log("STM_BOARD: ${STM_BOARD}")
    endif()
    
    
    end_section()

endif()