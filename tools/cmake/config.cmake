beginsection("CMAKE_CONFIG")


#! PORT !#
set(OPT_TYPE PORT)
t3_option(TICKS_TYPE def "unsigned long" "the base type used by the port for ticks")
t3_option(IMPL_SLEEP_MS bool OFF "does port implement sleep_ms?")
t3_option(IMPL_SLEEP_US bool OFF "does port implement sleep_us?")
t3_option(IMPL_PANIC bool OFF "does port implement panic?")
t3_option(IMPL_DATETIME bool OFF "does port implement datetime struct?")
t3_option(DEFAULT_UART_TX_PIN int 0 "default UART0 TX pin, normally to use communicating with debugger")
t3_option(DEFAULT_UART_RX_PIN int 1 "default UART0 RX pin, normally to use communicating with debugger")
t3_option(ENTRY_POINT_NAME def main "name of the entry point function (i.e. main)")
t3_option(INT16_FORMAT str "hi" "string format specifier for type int16_t")
t3_option(UINT16_FORMAT str "hu" "string format specifier for type uint16_t")
t3_option(INT32_FORMAT str "i" "string format specifier for type int32_t")
t3_option(UINT32_FORMAT str "u" "string format specifier for type uint32_t")
t3_option(INT64_FORMAT str "li" "string format specifier for type int64_t")
t3_option(UINT64_FORMAT str "lu" "string format specifier for type uint64_t")
t3_option(HAL_LOGGING bool OFF "whether or not the port implements it's own logging")
t3_option(LOG_ADD_NEWLINE bool OFF "whether or not the port adds a newline to the end of log messages")


#! SYS !#
set(OPT_TYPE SYS)
t3_option(MEM_TOTAL int "(1024 * 256)")
t3_option(FLASH_TOTAL int "(1024 * 256)")
t3_option(UPDATE_INTERVAL_MS int 10)
t3_option(SYSTICK_ENABLED bool OFF)
t3_option(SYSCOMM_ENABLED bool OFF)
t3_option(SYSCOMM_REQUIRE_ACKS bool OFF)
t3_option(BYTE_ORDER enum.byte_order_t BYTE_ORDER_LSB "the native byte order of the system")
t3_option(BIT_ORDER enum.bit_order_t BIT_ORDER_LSB "the native bit order of the system")
t3_option(THREADING_ENABLED bool OFF)


#! MOD !#
set(OPT_TYPE MOD)
t3_option(COLOR_MAX_BITDEPTH int 32 "maximum bitdepth for color values")
t3_option(USE_PIO bool OFF "whether or not to enable the PIO module, which requires a compatible RP2 port")


#! USR !#
set(OPT_TYPE USR)
# t3_option(IMPL_HASHTABLE def ht "hashtable implementation")
# t3_option(IMPL_HASHTABLE_INC str "t3/lib/${CFG_USR_IMPL_HASHTABLE}/${CFG_USR_IMPL_HASHTABLE}.h" "hashtable implementation header")
t3_option(IMPL_HASHTABLE_KEY_STRATEGY def HASHTABLE_KEY_STRATEGY_CHAINING) 
t3_option(THREADING_ENABLED bool OFF)
t3_option(ACTORS_ENABLED bool OFF)
t3_option(PRINT_FRAME_ALLOCS bool ON)
t3_option(DEBUG bool ON)
t3_option(SPI_FALLBACK_DEFAULT_PINS bool ON)
t3_option(GUI_MODE enum.gui_mode_t GUI_MODE_IMMEDIATE "the default GUI mode. modes are mutually exclusive and only one mode may be selected as they use similar resources and constructs that can conflict")




endsection("CMAKE_CONFIG")
