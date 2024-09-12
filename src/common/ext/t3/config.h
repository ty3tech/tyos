#pragma once

/*======== [MODULE_MENU_CONFIG.h] ========*/



#ifndef CFG_SYS_SYSCOMM_ENABLED
/* [CFG_SYS_SYSCOMM_ENABLED] */
# define CFG_SYS_SYSCOMM_ENABLED 1
#endif



#ifndef CFG_PORT_PICO_DEFAULT_UART_TX_PIN
#define CFG_PORT_PICO_DEFAULT_UART_TX_PIN 12
#endif

#ifndef CFG_PORT_PICO_DEFAULT_UART_RX_PIN
#define CFG_PORT_PICO_DEFAULT_UART_RX_PIN 13
#endif

/*======== [PORT_RP2_CONFIG.h] ========*/





#define CFG_SYS_MEM_TOTAL KB(256)
#define CFG_SYS_FLASH_TOTAL MB(2)
#define CFG_SYS_FLASH_MAX MB(16)


#define CFG_PORT_IMPL_SLEEP_MS 1


#define irq_flags_tr unsigned short
#define irq_handler_tr irq_handler_t


#define PICO_DEBUG_MALLOC 1


#ifndef PICO_DEFAULT_UART_TX_PIN
#define PICO_DEFAULT_UART_TX_PIN CFG_PORT_PICO_DEFAULT_UART_TX_PIN
#else
#pragma error "PICO_DEFAULT_UART_TX_PIN is already defined"
#endif

#ifndef PICO_DEFAULT_UART_RX_PIN
#define PICO_DEFAULT_UART_RX_PIN CFG_PORT_PICO_DEFAULT_UART_RX_PIN
#else
#pragma error "PICO_DEFAULT_UART_RX_PIN is already defined"
#endif

/*======== [BUILD_DEFAULT_CONFIG.h] ========*/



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
# define CFG_SYS_MEM_TOTAL (1024 * 256)
#endif

#ifndef CFG_SYS_FLASH_TOTAL
/* [CFG_SYS_FLASH_TOTAL] */
# define CFG_SYS_FLASH_TOTAL (1024 * 256)
#endif

#ifndef CFG_SYS_UPDATE_INTERVAL_MS
/* [CFG_SYS_UPDATE_INTERVAL_MS] */
# define CFG_SYS_UPDATE_INTERVAL_MS 10
#endif

#ifndef CFG_SYS_SYSTICK_ENABLED
/* [CFG_SYS_SYSTICK_ENABLED] */
# define CFG_SYS_SYSTICK_ENABLED 0
#endif

#ifndef CFG_SYS_SYSCOMM_ENABLED
/* [CFG_SYS_SYSCOMM_ENABLED] */
# define CFG_SYS_SYSCOMM_ENABLED 0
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
# define CFG_USR_IMPL_HASHTABLE_KEY_STRATEGY
#endif

#ifndef CFG_USR_THREADING_ENABLED
/* [CFG_USR_THREADING_ENABLED] */
# define CFG_USR_THREADING_ENABLED 0
#endif

#ifndef CFG_USR_ACTORS_ENABLED
/* [CFG_USR_ACTORS_ENABLED] */
# define CFG_USR_ACTORS_ENABLED 0
#endif

#ifndef CFG_USR_PRINT_FRAME_ALLOCS
/* [CFG_USR_PRINT_FRAME_ALLOCS] */
# define CFG_USR_PRINT_FRAME_ALLOCS 1
#endif



