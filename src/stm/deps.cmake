t3_target_link_libraries(t3_stm
    t3_stm_stm32f7xx_it
    t3_stm_can
    t3_stm_gpio
    t3_stm_usart
    t3_stm_adc
    t3_stm_aes
    t3_stm_core
    t3_stm_i2c
    t3_stm_i2s
    t3_stm_dma
    t3_stm_spi
    t3_stm_dac
    t3_stm_uart
    t3_stm_rng
    t3_stm_stm32f7xx_hal_msp
)

t3_target_link_libraries(t3_stm_stm32f7xx_it
    t3_stm_core
)

t3_target_link_libraries(t3_stm_can
    t3_stm_core
)

t3_target_link_libraries(t3_stm_gpio
    t3_stm_core
)

t3_target_link_libraries(t3_stm_usart
    t3_stm_core
)

t3_target_link_libraries(t3_stm_adc
    t3_stm_core
)

t3_target_link_libraries(t3_stm_aes
    t3_stm_core
)

t3_target_link_libraries(t3_stm_i2c
    t3_stm_core
)

t3_target_link_libraries(t3_stm_i2s
    t3_stm_core
)

t3_target_link_libraries(t3_stm_dma
    t3_stm_core
)

t3_target_link_libraries(t3_stm_spi
    t3_stm_core
)

t3_target_link_libraries(t3_stm_dac
    t3_stm_core
)

t3_target_link_libraries(t3_stm_uart
    t3_stm_usart
)

t3_target_link_libraries(t3_stm_rng
    t3_stm_core
)

t3_target_link_libraries(t3_stm_stm32f7xx_hal_msp
    t3_stm_core
)

