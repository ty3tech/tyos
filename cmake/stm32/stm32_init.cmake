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
        log("ADDING STM32 HAL_CAPS")
        t3_include_hal_caps(
            ${T3_HAL_PATH}/boards/${HAL_BOARD}_caps.cmake
            ${T3_HAL_PATH}/boards/${HAL_BOARD_SERIES}_caps.cmake
        )
    endmacro()


    macro(t3_init_toolchain)
        include(${STM32_CMAKE_DIR}/stm32_toolchain.cmake)
    endmacro()


    set(CMAKE_C_STANDARD 11)
    set(CMAKE_CXX_STANDARD 11)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_C_EXTENSIONS ON)

    # set(TOOLCHAIN_PATH "/usr/local/arm/")
    var(TOOLCHAIN_BIN_PATH "/usr/local/arm/bin/")

    # Validate that STM32CubeMX code is compatible with C standard
    if(CMAKE_C_STANDARD LESS 11)
        error("Generated code requires C11 or higher")
    endif()


    stm32_get_part_number(HAL_BOARD_SERIES 4 "xx")
    stm32_get_part_number(HAL_BOARD 9)

    log("HAL_BOARD: ${HAL_BOARD}")
    log("HAL_BOARD_SERIES: ${HAL_BOARD_SERIES}")


    end_section("INIT_STM32")

endif()