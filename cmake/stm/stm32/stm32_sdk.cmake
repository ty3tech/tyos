set(ENV{LOG_TAG} "STM32")
log("creating stm32_sdk lib")

add_library(stm32_sdk INTERFACE)

# Enable CMake support for ASM and C languages
enable_language(C ASM)

stm_get_part_number(compiler_flag_name 5)
string(TOUPPER ${compiler_flag_name} compiler_flag_name)
string(APPEND compiler_flag_name "xx")
log("compiler_flag_name: ${compiler_flag_name}")

add_definitions(
    -DUSE_HAL_DRIVER
    -D${compiler_flag_name}
    -DCORE_CM7
    -D$<$<CONFIG:Debug>:DEBUG>
    -DSTM32F730xx
)
# target_compile_definitions(stm32_sdk INTERFACE 
# 	USE_HAL_DRIVER 
#     ${compiler_flag_name}
# 	# STM32F730xx
#     $<$<CONFIG:Debug>:DEBUG>
# )

target_include_directories(stm32_sdk INTERFACE
    ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Inc
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Inc
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Inc/Legacy
    ${ARM_SDK}/CMSIS/Device/ST/${HAL_BOARD_SERIES}/Include
    ${ARM_SDK}/CMSIS/Include
)

stm_get_part_number(startup_name 5 "xx")

target_sources(stm32_sdk INTERFACE
    # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/main.c
    # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/gpio.c
    # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/adc.c
    # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/aes.c
    # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/can.c
    # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/dac.c
    # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/dma.c
    # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/i2c.c
    # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/i2s.c
    # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/rng.c
    # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/spi.c
    # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/usart.c
    ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_it.c
    ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_msp.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_adc.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_adc_ex.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_rcc.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_rcc_ex.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_flash.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_flash_ex.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_gpio.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_dma.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_dma_ex.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_pwr.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_pwr_ex.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_cortex.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_i2c.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_i2c_ex.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_exti.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_cryp.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_cryp_ex.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_can.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_dac.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_dac_ex.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_i2s.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_rng.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_spi.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_spi_ex.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_tim.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_tim_ex.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_uart.c
    ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_uart_ex.c
    ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/system_${HAL_BOARD_SERIES}.c
    ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/sysmem.c
    ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/syscalls.c
    ${HAL_SDK}/config/${HAL_BOARD_SERIES}/startup_${startup_name}.s
)

target_link_directories(stm32_sdk INTERFACE
)

target_link_libraries(stm32_sdk INTERFACE
)

# Validate that STM32CubeMX code is compatible with C standard
if(CMAKE_C_STANDARD LESS 11)
    error("Generated code requires C11 or higher")
endif()


