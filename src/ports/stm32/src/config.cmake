
add_library(t3_stm32
    __init__.c
    gpio.c
)

target_include_directories(t3_stm32 ${CMAKE_CURRENT_LIST_DIR}/inc)

t3_target_link_libraries(t3_stm32
    stm32_sdk
    t3_core
    t3_hal
)



function(get_target_sources out_var)
    list(APPEND tmp_var
        gpio.c
    )
    set(${out_var} ${tmp_var} PARENT_SCOPE)
endfunction()



macro(pre_configure_target target)
    # TODO: add any src/inc files here from the sdk based on configured modules/caps 
    # instead of alsways linking the entire sdk?
endmacro()



macro(post_configure_target target)
    log("INCLUDING STM32_SDK!")
    t3_target_link_libraries(${target}
        stm32_sdk
    )

    # log("INCLUDING: ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Inc")
    # log("INCLUDING: ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Inc")
        
    # target_include_directories(${target} PUBLIC
    #     ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Inc
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Inc
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Inc/Legacy
    #     ${ARM_SDK}/CMSIS/Device/ST/${HAL_BOARD_SERIES}/Include
    #     ${ARM_SDK}/CMSIS/Include
    # )

    # stm_get_part_number(startup_name 5 "xx")

    # t3_target_sources(${target} PUBLIC
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/main.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/gpio.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/adc.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/aes.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/can.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/dac.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/dma.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/i2c.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/i2s.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/rng.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/spi.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/usart.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_it.c
    #     # ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_msp.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_adc.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_adc_ex.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_rcc.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_rcc_ex.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_flash.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_flash_ex.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_gpio.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_dma.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_dma_ex.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_pwr.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_pwr_ex.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_cortex.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_i2c.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_i2c_ex.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_exti.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_cryp.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_cryp_ex.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_can.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_dac.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_dac_ex.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_i2s.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_rng.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_spi.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_spi_ex.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_tim.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_tim_ex.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_uart.c
    #     ${HAL_SDK}/hal/${HAL_BOARD_SERIES}/Src/${HAL_BOARD_SERIES}_hal_uart_ex.c
    #     ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/system_${HAL_BOARD_SERIES}.c
    #     ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/sysmem.c
    #     ${HAL_SDK}/config/${HAL_BOARD_SERIES}/Src/syscalls.c
    #     ${HAL_SDK}/config/${HAL_BOARD_SERIES}/startup_${startup_name}.s
    # )

endmacro()