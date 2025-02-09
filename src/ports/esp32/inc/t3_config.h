#define CFG_PORT_TICKS_TYPE uint32_t

#define CFG_PORT_INT16_FORMAT "%i"
#define CFG_PORT_UINT16_FORMAT "%hu"
#define CFG_PORT_INT32_FORMAT "%li"
#define CFG_PORT_UINT32_FORMAT "%u"
#define CFG_PORT_INT64_FORMAT "%lli"
#define CFG_PORT_UINT64_FORMAT "%lu"
#define CFG_PORT_HAL_LOGGING 1

#define CFG_PORT_ENTRY_POINT_NAME app_main

#define LOG_LOCAL_LEVEL ESP_LOG_VERBOSE

#ifndef irq_handler_tr
typedef void(*irq_handler_t)(void *args);
#define irq_handler_tr irq_handler_t
#endif