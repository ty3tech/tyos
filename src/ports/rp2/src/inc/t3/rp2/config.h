#pragma once



#define CFG_SYS_MEM_TOTAL KB(256)
#define CFG_SYS_FLASH_TOTAL MB(2)
#define CFG_SYS_FLASH_MAX MB(16)


#define CFG_PORT_IMPL_SLEEP_MS 1


#define irq_flags_tr unsigned short
#define irq_handler_tr irq_handler_t


#define PICO_DEBUG_MALLOC 1
