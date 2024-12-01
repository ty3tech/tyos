
macro(oscap cap_name)
    # ARGN is an optional list of CAPS requirements for this OS_CAP
    # the requirements can be HAL_CAPS or other OS_CAPS, which may in turn contain other requirements
    # if no requirements are specified, the OS_CAP can always be enabled
    # if any requirements are specified, the HAL_CAPS must be set for the OS_CAP to be enabled
    set(OS_CAPS_${cap_name} ${ARGN})
endmacro()


# HW_CAPS are hardware capabilities that exist on the target board or hardware
# defining a HW_CAP only specifies the capability, not the implementation
# HAL_CAPS normally require their corresponding HW_CAPS to exist
set_property(GLOBAL PROPERTY HW_CAPS
    HW_CAPS_ADC
    HW_CAPS_DAC
    HW_CAPS_AES
    HW_CAPS_DIVIDER
    HW_CAPS_DAC
    HW_CAPS_DMA
    HW_CAPS_DMA_EX
    HW_CAPS_GPIO
    HW_CAPS_I2C
    HW_CAPS_I2C_EX
    HW_CAPS_IRQ
    HW_CAPS_MATH
    HW_CAPS_PIO
    HW_CAPS_PWM_OUT
    HW_CAPS_PWM_IN
    HW_CAPS_PWR
    HW_CAPS_PWR_EX
    HW_CAPS_RAND
    HW_CAPS_SPI
    HW_CAPS_TIME
    HW_CAPS_UART
    HW_CAPS_WIFI
    HW_CAPS_BLE
)


# HAL_CAPS expose the hardware access layer in the build and are usually 1:1 with HW_CAPS
# the corresponding HW_CAPS must exist for the HAL_CAP to be enabled
# defining a HAL_CAP only specifies the capability, not the implementation
# some OS_CAPS may require certain HAL_CAPS to be enabled
set_property(GLOBAL PROPERTY HAL_CAPS
    HAL_CAPS_ADC
    HAL_CAPS_DAC
    HAL_CAPS_AES
    HAL_CAPS_DIVIDER
    HAL_CAPS_DAC
    HAL_CAPS_DMA
    HAL_CAPS_DMA_EX
    HAL_CAPS_GPIO
    HAL_CAPS_I2C
    HAL_CAPS_I2C_EX
    HAL_CAPS_IRQ
    HAL_CAPS_MATH
    HAL_CAPS_PIO
    HAL_CAPS_PWM_OUT
    HAL_CAPS_PWM_IN
    HAL_CAPS_PWR
    HAL_CAPS_PWR_EX
    HAL_CAPS_RAND
    HAL_CAPS_SPI
    HAL_CAPS_TIME
    HAL_CAPS_UART
    HAL_CAPS_WIFI
    HAL_CAPS_BLE
)


# OS_CAPS are software capabilities that are implemented in the T3 framework
# they may or may not depend on HAL_CAPS or other OS_CAPS, libs, etc.

# oscap(CORE_EVENTS)

# oscap(IO_ADC HAL_CAPS_ADC)
# oscap(IO_PWM HAL_CAPS_PWM)

# oscap(IO_ALL OS_CAPS_PINS OS_CAPS_ADC OS_CAPS_PWM OS_CAPS_SPI OS_CAPS_I2C OS_CAPS_UART OS_CAPS_CAN OS_CAPS_DMA)

# TODO: what to call these?
# set_property(GLOBAL PROPERTY T3_OS_CAPS
set_property(GLOBAL PROPERTY OS_CAPS
    # //** T3 CORE MODULES **/
    OS_CAPS_CORE_EVENTS
    OS_CAPS_CORE_LOG
    OS_CAPS_CORE_MATH
    OS_CAPS_CORE_PLOT
    OS_CAPS_CORE_RAND
    OS_CAPS_CORE_TIME

    # //** T3 IO MODULES **/
    OS_CAPS_IO_GPIO
    OS_CAPS_IO_ADC
    OS_CAPS_IO_SPI
    OS_CAPS_IO_CONTROLS
    OS_CAPS_IO_LCD
    OS_CAPS_IO_MCP3200
    OS_CAPS_IO_PEAK_DETECT
    OS_CAPS_IO_PWM
    OS_CAPS_IO_SNx4595

    # //** T3 AUDIO MODULES **/
    OS_CAPS_AUDIO_EFFECTS
    OS_CAPS_AUDIO_FREQ_MON
    OS_CAPS_AUDIO_MUSIC
    OS_CAPS_AUDIO_PLAYBACK
    OS_CAPS_AUDIO_SN74689
    OS_CAPS_AUDIO_SONG
    OS_CAPS_AUDIO_SOUND
    OS_CAPS_AUDIO_SPECTRUM

    # //** T3 NET MODULES **/
    OS_CAPS_NET_TCP
    OS_CAPS_NET_HTTP
    OS_CAPS_NET_WIFI_CLIENT
    OS_CAPS_NET_WIFI_SERVER
    OS_CAPS_NET_WIFI_AP
    OS_CAPS_NET_BLE
)


