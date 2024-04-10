
include(${T3_CMAKE_PATH}/utils.cmake)

begin_section("TOOLCHAIN_INIT")

if (NOT DEFINED HAL_BOARD)
    error("HAL_BOARD not specified!")
endif()

string(SUBSTRING "${HAL_BOARD}" 0 3 platform)

if ("${platform}" STREQUAL "stm")
    # TODO: add detection for stm8 vs stm32?
    include(${T3_CMAKE_PATH}/stm32/stm32_init.cmake)
    stm_select_board(${HAL_BOARD})
    t3_init_toolchain()
elseif("${platform}" STREQUAL "rp2")

elseif("${platform}" STREQUAL "avr")

else()
    error("unknown or undefined platform: ${platform}")
endif()

end_section()