

/*======== PORT CONFIGS ========*/

#ifndef CFG_PORT_IMPL_SLEEP_MS
/* [CFG_PORT_IMPL_SLEEP_MS] */
/* does port implement sleep_ms? */
/* default: OFF */
# cmakedefine01 CFG_PORT_IMPL_SLEEP_MS
#endif

#ifndef CFG_PORT_IMPL_DATETIME
/* [CFG_PORT_IMPL_DATETIME] */
/* does port implement datetime struct? */
/* default: OFF */
# cmakedefine01 CFG_PORT_IMPL_DATETIME
#endif

#ifndef CFG_PORT_DEFAULT_UART_TX_PIN
/* [CFG_PORT_DEFAULT_UART_TX_PIN] */
/* default UART0 TX pin, normally to use communicating with debugger */
/* default: 0 */
# cmakedefine CFG_PORT_DEFAULT_UART_TX_PIN @CFG_PORT_DEFAULT_UART_TX_PIN@
#endif

#ifndef CFG_PORT_DEFAULT_UART_RX_PIN
/* [CFG_PORT_DEFAULT_UART_RX_PIN] */
/* default UART0 RX pin, normally to use communicating with debugger */
/* default: 1 */
# cmakedefine CFG_PORT_DEFAULT_UART_RX_PIN @CFG_PORT_DEFAULT_UART_RX_PIN@
#endif



/*======== SYS CONFIGS ========*/

#ifndef CFG_SYS_MEM_TOTAL
/* [CFG_SYS_MEM_TOTAL] */
/* default: (1024 * 256) */
# cmakedefine CFG_SYS_MEM_TOTAL @CFG_SYS_MEM_TOTAL@
#endif

#ifndef CFG_SYS_FLASH_TOTAL
/* [CFG_SYS_FLASH_TOTAL] */
/* default: (1024 * 256) */
# cmakedefine CFG_SYS_FLASH_TOTAL @CFG_SYS_FLASH_TOTAL@
#endif

#ifndef CFG_SYS_UPDATE_INTERVAL_MS
/* [CFG_SYS_UPDATE_INTERVAL_MS] */
/* default: 10 */
# cmakedefine CFG_SYS_UPDATE_INTERVAL_MS @CFG_SYS_UPDATE_INTERVAL_MS@
#endif

#ifndef CFG_SYS_SYSTICK_ENABLED
/* [CFG_SYS_SYSTICK_ENABLED] */
/* default: OFF */
# cmakedefine01 CFG_SYS_SYSTICK_ENABLED
#endif

#ifndef CFG_SYS_SYSCOMM_ENABLED
/* [CFG_SYS_SYSCOMM_ENABLED] */
/* default: OFF */
# cmakedefine01 CFG_SYS_SYSCOMM_ENABLED
#endif

#ifndef CFG_SYS_BYTE_ORDER
/* [CFG_SYS_BYTE_ORDER] */
/* the native byte order of the system */
/* enum: byte_order_t */
/* default: BYTE_ORDER_LSB */
# cmakedefine CFG_SYS_BYTE_ORDER @CFG_SYS_BYTE_ORDER@
#endif

#ifndef CFG_SYS_BIT_ORDER
/* [CFG_SYS_BIT_ORDER] */
/* the native bit order of the system */
/* enum: bit_order_t */
/* default: BIT_ORDER_LSB */
# cmakedefine CFG_SYS_BIT_ORDER @CFG_SYS_BIT_ORDER@
#endif



/*======== USR CONFIGS ========*/

#ifndef CFG_USR_IMPL_HASHTABLE
/* [CFG_USR_IMPL_HASHTABLE] */
/* hashtable implementation */
/* default: ht */
# cmakedefine CFG_USR_IMPL_HASHTABLE @CFG_USR_IMPL_HASHTABLE@
#endif

#ifndef CFG_USR_IMPL_HASHTABLE_INC
/* [CFG_USR_IMPL_HASHTABLE_INC] */
/* hashtable implementation header */
/* default: t3/lib/${CFG_USR_IMPL_HASHTABLE}/${CFG_USR_IMPL_HASHTABLE}.h */
# cmakedefine CFG_USR_IMPL_HASHTABLE_INC "@CFG_USR_IMPL_HASHTABLE_INC@"
#endif

#ifndef CFG_USR_IMPL_HASHTABLE_KEY_STRATEGY
/* [CFG_USR_IMPL_HASHTABLE_KEY_STRATEGY] */
/* default: HASHTABLE_KEY_STRATEGY_CHAINING */
# cmakedefine CFG_USR_IMPL_HASHTABLE_KEY_STRATEGY @CFG_USR_IMPL_HASHTABLE_KEY_STRATEGY@
#endif

#ifndef CFG_USR_THREADING_ENABLED
/* [CFG_USR_THREADING_ENABLED] */
/* default: OFF */
# cmakedefine01 CFG_USR_THREADING_ENABLED
#endif

#ifndef CFG_USR_ACTORS_ENABLED
/* [CFG_USR_ACTORS_ENABLED] */
/* default: OFF */
# cmakedefine01 CFG_USR_ACTORS_ENABLED
#endif

#ifndef CFG_USR_PRINT_FRAME_ALLOCS
/* [CFG_USR_PRINT_FRAME_ALLOCS] */
/* default: ON */
# cmakedefine01 CFG_USR_PRINT_FRAME_ALLOCS
#endif

