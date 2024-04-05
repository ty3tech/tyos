t3_add_hal_caps(
    HAL_CAPS_IO_PINS
    HAL_CAPS_IO_UART
)

t3_add_mods(
    T3_MOD_CORE_LOG
)


# //** T3 CORE MODULES **/
#define T3_MOD_CORE_EVENTS
#define T3_MOD_CORE_LOG
#define T3_MOD_CORE_MATH
#define T3_MOD_CORE_PLOT
#define T3_MOD_CORE_RAND
#define T3_MOD_CORE_TIME

# //** T3 IO MODULES **/
#define T3_MOD_IO_SPI
#define T3_MOD_IO_CONTROLS
#define T3_MOD_IO_LCD
#define T3_MOD_IO_MCP3200
#define T3_MOD_IO_PEAK_DETECT
#define T3_MOD_IO_PWM
#define T3_MOD_IO_SN74595

# //** T3 AUDIO MODULES **/
#define T3_MOD_AUDIO_EFFECTS
#define T3_MOD_AUDIO_FREQ_MON
#define T3_MOD_AUDIO_MUSIC
#define T3_MOD_AUDIO_PLAYBACK
#define T3_MOD_AUDIO_SN74689
#define T3_MOD_AUDIO_SONG
#define T3_MOD_AUDIO_SOUND
#define T3_MOD_AUDIO_SPECTRUM



#//** HAL CAPS **/
#define HAL_CAPS_TIME
#define HAL_CAPS_DIVIDER
#define HAL_CAPS_RAND
#define HAL_CAPS_IO_PINS
#define HAL_CAPS_IRQ
#define HAL_CAPS_SPI
#define HAL_CAPS_ADC
#define HAL_CAPS_MATH
#define HAL_CAPS_PIO
#define HAL_CAPS_UART
#define HAL_CAPS_I2C // not implemented yet