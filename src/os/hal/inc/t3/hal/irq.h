#pragma once

#include "t3/hal/core.h"
#include "t3/events.h"
// TODO: hal shouldn't be allowed to reference core directly

#if HAL_CAPS(IRQ)


typedef enum {
    IRQ_TYPE_UNKNOWN,
    IRQ_TYPE_UART,
    IRQ_TYPE_SPI,
    IRQ_TYPE_QSPI,
    IRQ_TYPE_I2C,
    IRQ_TYPE_GPIO,
    IRQ_TYPE_ADC,
    IRQ_TYPE_DAC,
    IRQ_TYPE_DMA,
    IRQ_TYPE_TIMER,
    IRQ_TYPE_RTC,
    IRQ_TYPE_CLOCK,
    IRQ_TYPE_WATCHDOG,
    IRQ_TYPE_PROC,
    IRQ_TYPE_PWM,
    IRQ_TYPE_USB,
    IRQ_TYPE_CAN,
    IRQ_TYPE_ETH,
    IRQ_TYPE_XIP, // execute-in-place hardware
    IRQ_TYPE_PIO, // rp2040 specific
    IRQ_TYPE_SYSTEM, // for use by other system components
    IRQ_TYPE_OS, // for use by the OS
    IRQ_TYPE_USER, // for use by user code
    IRQ_TYPE_COUNT, // total number of IRQ types
} irq_type_t;

// TODO: could be 8-bit but event_manager/hashtable currently only supports 32-bit integer-based event IDs
typedef uint8_t irq_event_t;


extern irq_event_t IRQ_EVENT_TRIGGERED;
extern irq_event_t IRQ_EVENT_RX;
extern irq_event_t IRQ_EVENT_TX;
extern irq_event_t IRQ_EVENT_LOW;
extern irq_event_t IRQ_EVENT_HIGH;
extern irq_event_t IRQ_EVENT_EDGE_RISE;
extern irq_event_t IRQ_EVENT_EDGE_FALL;
extern irq_event_t IRQ_EVENT_EDGE_CHANGE;
// event_args: gpio_irq_event_args_t
extern irq_event_t IRQ_EVENT_GPIO;
extern irq_event_t IRQ_EVENT_DMA_FINISHED;
extern irq_event_t IRQ_EVENT_ERROR;



// #define IRQ_FLAG_NONE 0
// #define IRQ_FLAG_ENABLED 1
// #define IRQ_FLAG_HARDWARE 2
// #define IRQ_FLAG_USER 4
// #define IRQ_FLAG_RX 8
// #define IRQ_FLAG_TX 16
// #define IRQ_FLAG_LOW 32
// #define IRQ_FLAG_HIGH 64
// #define IRQ_FLAG_EDGE_RISE 128
// #define IRQ_FLAG_EDGE_FALL 256
// #define IRQ_FLAG_PORT 512

typedef enum {
    IRQ_FLAG_NONE = 0,
    IRQ_FLAG_ENABLED = 1,
    IRQ_FLAG_HARDWARE = 2,
    IRQ_FLAG_USER = 4,
    IRQ_FLAG_RX = 8,
    IRQ_FLAG_TX = 16,
    IRQ_FLAG_LOW = 32,
    IRQ_FLAG_HIGH = 64,
    IRQ_FLAG_EDGE_RISE = 128,
    IRQ_FLAG_EDGE_FALL = 256,
    IRQ_FLAG_EDGE_CHANGE = IRQ_FLAG_EDGE_RISE | IRQ_FLAG_EDGE_FALL,
    IRQ_FLAG_PORT = 512,
} irq_flags_t;

typedef enum {
    IRQ_EVENT_TYPE_NONE = 0,
    IRQ_EVENT_TYPE_TRIGGERED = 1,
    IRQ_EVENT_TYPE_RX = 2,
    IRQ_EVENT_TYPE_TX = 4,
    IRQ_EVENT_TYPE_LOW = 8,
    IRQ_EVENT_TYPE_HIGH = 16,
    IRQ_EVENT_TYPE_EDGE_RISE = 32,
    IRQ_EVENT_TYPE_EDGE_FALL = 64,
    IRQ_EVENT_TYPE_DMA_FINISHED = 128,
    IRQ_EVENT_TYPE_ERROR = 256,
    // aggregate event types
    IRQ_EVENT_TYPE_EDGE_CHANGE = IRQ_EVENT_TYPE_EDGE_RISE | IRQ_EVENT_TYPE_EDGE_FALL,
    IRQ_EVENT_TYPE_GPIO = IRQ_EVENT_TYPE_TRIGGERED | IRQ_EVENT_TYPE_LOW | IRQ_EVENT_TYPE_HIGH | IRQ_EVENT_TYPE_EDGE_CHANGE,
} irq_event_type_t;


#ifndef irq_inst_num_tr
#define irq_inst_num_tr inst_num_t
#endif

#ifndef irq_mask_tr
typedef unsigned int irq_mask_t;
#define irq_mask_tr irq_mask_t
#endif

#ifndef irq_handler_tr
typedef void(*irq_handler_t)(void);
#define irq_handler_tr irq_handler_t
#endif


typedef struct __irq {
    irq_flags_t flags;
    irq_event_type_t event_types;
    event_manager_t events;
    irq_inst_num_tr inst_num;
    irq_inst_num_tr sub_inst_num;
    irq_type_t type;
    bool enabled; // status? 
    bool enqueue_events; // whether to enqueue events or emit directly
    priority_t priority;
    irq_handler_tr handler;
    impl_t impl;
} irq_t;

typedef struct {
    irq_mask_tr active_irqs; // bitmask of active irqs
    irq_t irqs[BOARD_IRQ_COUNT];
    inst_num_t irq_cnt;
} irq_ctrl_t;


extern code_t hal_irq_init(irq_t *self);
extern code_t hal_irq_enable(irq_t *self);
extern code_t hal_irq_disable(irq_t *self);
extern code_t hal_irq_disable_all();
extern code_t hal_irq_enable_all();
extern code_t hal_irq_set_priority(inst_num_t inst_num, priority_t new_priority);
extern inst_num_t hal_irq_get_type_inst(irq_type_t irq_type, inst_num_t sub_inst_num);
extern irq_mask_tr hal_irq_get_pending_mask();
extern irq_mask_tr hal_irq_get_enabled_mask();

#endif