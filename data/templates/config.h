

/*======== PORT CONFIGS ========*/

#ifndef CFG_PORT_IMPL_SLEEP_MS
/* [CFG_PORT_IMPL_SLEEP_MS] */
/* does port implement sleep_ms */
/* default: OFF */
# define CFG_PORT_IMPL_SLEEP_MS 0
#endif

#ifndef CFG_PORT_PICO_DEFAULT_UART_TX_PIN
/* [CFG_PORT_PICO_DEFAULT_UART_TX_PIN] */
/* default UART0 TX pin */
/* default: 0 */
/* #undef CFG_PORT_PICO_DEFAULT_UART_TX_PIN */
#endif

#ifndef CFG_PORT_PICO_DEFAULT_UART_RX_PIN
/* [CFG_PORT_PICO_DEFAULT_UART_RX_PIN] */
/* default UART0 RX pin */
/* default: 1 */
# define CFG_PORT_PICO_DEFAULT_UART_RX_PIN 1
#endif



/*======== SYS CONFIGS ========*/

#ifndef CFG_SYS_MEM_TOTAL
/* [CFG_SYS_MEM_TOTAL] */
/* default: (1024 * 256) */
# define CFG_SYS_MEM_TOTAL (1024 * 256)
#endif

#ifndef CFG_SYS_FLASH_TOTAL
/* [CFG_SYS_FLASH_TOTAL] */
/* default: (1024 * 256) */
# define CFG_SYS_FLASH_TOTAL (1024 * 256)
#endif

#ifndef CFG_SYS_UPDATE_INTERVAL_MS
/* [CFG_SYS_UPDATE_INTERVAL_MS] */
/* default: 10 */
# define CFG_SYS_UPDATE_INTERVAL_MS 10
#endif

#ifndef CFG_SYS_SYSTICK_ENABLED
/* [CFG_SYS_SYSTICK_ENABLED] */
/* default: OFF */
# define CFG_SYS_SYSTICK_ENABLED 0
#endif

#ifndef CFG_SYS_SYSCOMM_ENABLED
/* [CFG_SYS_SYSCOMM_ENABLED] */
/* default: OFF */
# define CFG_SYS_SYSCOMM_ENABLED 0
#endif

#ifndef CFG_SYS_BYTE_ORDER
/* [CFG_SYS_BYTE_ORDER] */
/* the native byte order of the system */
/* enum: byte_order_t */
/* default: BYTE_ORDER_LSB */
# define CFG_SYS_BYTE_ORDER BYTE_ORDER_LSB
#endif

#ifndef CFG_SYS_BIT_ORDER
/* [CFG_SYS_BIT_ORDER] */
/* the native bit order of the system */
/* enum: bit_order_t */
/* default: BIT_ORDER_LSB */
# define CFG_SYS_BIT_ORDER BIT_ORDER_LSB
#endif



/*======== USR CONFIGS ========*/

#ifndef CFG_USR_IMPL_HASHTABLE
/* [CFG_USR_IMPL_HASHTABLE] */
/* hashtable implementation */
/* default: ht */
# define CFG_USR_IMPL_HASHTABLE ht
#endif

#ifndef CFG_USR_IMPL_HASHTABLE_INC
/* [CFG_USR_IMPL_HASHTABLE_INC] */
/* hashtable implementation header */
/* default: t3/lib/ht/ht.h */
# define CFG_USR_IMPL_HASHTABLE_INC "t3/lib/ht/ht.h"
#endif

#ifndef CFG_USR_IMPL_HASHTABLE_KEY_STRATEGY
/* [CFG_USR_IMPL_HASHTABLE_KEY_STRATEGY] */
/* default: HASHTABLE_KEY_STRATEGY_CHAINING */
# define CFG_USR_IMPL_HASHTABLE_KEY_STRATEGY HASHTABLE_KEY_STRATEGY_CHAINING
#endif

#ifndef CFG_USR_THREADING_ENABLED
/* [CFG_USR_THREADING_ENABLED] */
/* default: OFF */
# define CFG_USR_THREADING_ENABLED 0
#endif

#ifndef CFG_USR_ACTORS_ENABLED
/* [CFG_USR_ACTORS_ENABLED] */
/* default: OFF */
# define CFG_USR_ACTORS_ENABLED 0
#endif

#ifndef CFG_USR_PRINT_FRAME_ALLOCS
/* [CFG_USR_PRINT_FRAME_ALLOCS] */
/* default: ON */
# define CFG_USR_PRINT_FRAME_ALLOCS 1
#endif

