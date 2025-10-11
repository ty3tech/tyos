#pragma once


// #define CFG_PORT_TICKS_TYPE uint64_t

// #define CFG_SYS_MEM_TOTAL KB(256)
// #define CFG_SYS_FLASH_TOTAL MB(2)
// #define CFG_SYS_FLASH_MAX MB(16)


// #define CFG_PORT_IMPL_SLEEP_MS 1
// #define CFG_PORT_IMPL_SLEEP_US 1


// #define PICO_DEBUG_MALLOC 1

// #ifndef CFG_SYS_BYTE_ORDER
// #define CFG_SYS_BYTE_ORDER BYTE_ORDER_LSB
// #endif


#ifndef PICO_DEFAULT_UART_TX_PIN
#ifdef CFG_PORT_DEFAULT_UART_TX_PIN
#define PICO_DEFAULT_UART_TX_PIN CFG_PORT_DEFAULT_UART_TX_PIN
#endif
#else
// #pragma error "DEFAULT_UART_TX_PIN is already defined"
#endif

#ifndef PICO_DEFAULT_UART_RX_PIN
#ifdef CFG_PORT_DEFAULT_UART_RX_PIN
#define PICO_DEFAULT_UART_RX_PIN CFG_PORT_DEFAULT_UART_RX_PIN
#endif
#else
// #pragma error "DEFAULT_UART_RX_PIN is already defined"
#endif


// #ifndef CFG_PORT_IMPL_DATETIME
// #define CFG_PORT_IMPL_DATETIME 0
// #define PICO_INCLUDE_RTC_DATETIME 0
// #else
// // #pragma error "CFG_PORT_IMPL_DATETIME is already defined"
// #endif


// #ifndef CFG_PORT_LOG_ADD_NEWLINE
// #define CFG_PORT_LOG_ADD_NEWLINE 0
// #endif