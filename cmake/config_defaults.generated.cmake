beginsection("CMAKE_CONFIG_DEFAULTS")


set(CFG_PORT_IMPL_SLEEP_MS OFF CACHE BOOL "does port implement sleep_ms?")
set(CFG_PORT_IMPL_DATETIME OFF CACHE BOOL "does port implement datetime struct?")
set(CFG_PORT_DEFAULT_UART_TX_PIN OFF CACHE BOOL "default UART0 TX pin, normally to use communicating with debugger")
set(CFG_PORT_DEFAULT_UART_RX_PIN "1" CACHE STRING "default UART0 RX pin, normally to use communicating with debugger")
set(CFG_SYS_MEM_TOTAL "(1024 * 256)" CACHE STRING "(no description)")
set(CFG_SYS_FLASH_TOTAL "(1024 * 256)" CACHE STRING "(no description)")
set(CFG_SYS_UPDATE_INTERVAL_MS "10" CACHE STRING "(no description)")
set(CFG_SYS_SYSTICK_ENABLED OFF CACHE BOOL "(no description)")
set(CFG_SYS_SYSCOMM_ENABLED OFF CACHE BOOL "(no description)")
set(CFG_SYS_BYTE_ORDER "BYTE_ORDER_LSB" CACHE STRING "the native byte order of the system")
set(CFG_SYS_BIT_ORDER "BIT_ORDER_LSB" CACHE STRING "the native bit order of the system")
set(CFG_USR_IMPL_HASHTABLE "ht" CACHE STRING "hashtable implementation")
set(CFG_USR_IMPL_HASHTABLE_INC "t3/lib/${CFG_USR_IMPL_HASHTABLE}/${CFG_USR_IMPL_HASHTABLE}.h" CACHE STRING "hashtable implementation header")
set(CFG_USR_IMPL_HASHTABLE_KEY_STRATEGY "HASHTABLE_KEY_STRATEGY_CHAINING" CACHE STRING "(no description)")
set(CFG_USR_THREADING_ENABLED OFF CACHE BOOL "(no description)")
set(CFG_USR_ACTORS_ENABLED OFF CACHE BOOL "(no description)")
set(CFG_USR_PRINT_FRAME_ALLOCS ON CACHE BOOL "(no description)")


endsection("CMAKE_CONFIG_DEFAULTS")
