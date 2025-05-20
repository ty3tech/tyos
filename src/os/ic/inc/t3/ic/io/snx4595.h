
#pragma once

#include "t3/core.h"
#include "t3/ic/io/snx4.h"
#include "t3/io/pins.h"
#include "t3/io/spi.h"
#include "t3/core/atomic.h"


#if OS_CAPS(IC_SNx4595)


typedef struct __snx4595 snx4595_t;

#define SNx4595_PIN_COUNT         8
#define SNx4595_DEFAULT_BYTE_ORDER BYTE_ORDER_LSB
#define SNx4595_DEFAULT_BIT_ORDER  BIT_ORDER_LSB
// TODO: find out what this is
#define SNx4595_MAX_CHAIN_LEN     4
// TODO: this is not correct, nor does it appear to be used anywhere
#define snx4595_DEF_BAUD_RATE     100000

typedef enum {
    SNx4595_INTERFACE_MODE_UNKNOWN,
    SNx4595_INTERFACE_MODE_GPIO,
    SNx4595_INTERFACE_MODE_SERIAL,
    SNx4595_INTERFACE_MODE_CUSTOM,
} snx4595_interface_mode_t;

typedef enum {
    SNx4595_FLAGS_NONE = 0,
    SNx4595_FLAGS_AUTO_FLUSH = 1,
    SNx4595_FLAGS_INVERT_OUTPUT = 2,
    SNx4595_FLAGS_DIRTY = 4,
    SNx4595_FLAGS_LATCH_EVERY_BIT = 8,
    SNx4595_FLAGS_LATCH_EVERY_BYTE = 16,
    SNx4595_FLAGS_REVERSE_BIT_ORDER = 32,
    SNx4595_FLAGS_REVERSE_BYTE_ORDER = 64,
} snx4595_flags_t;

typedef struct {
    impl_t impl;
    code_t (*begin_op)(snx4595_t *self);
    code_t (*shift_bit_out)(snx4595_t *self, bool bit);
    code_t (*latch)(snx4595_t *self);
    code_t (*clock_pulse)(snx4595_t *self);
    code_t (*end_op)(snx4595_t *self);
    void (*dispose)(snx4595_t *self);
} snx4595_interface_t;

typedef struct {
    snx4595_interface_t base;
    // serial data input
    io_pin_t *ser;
    // storage register clock
    io_pin_t *rclk;
    // shift register clock
    io_pin_t *srclk;
    // output enable
    io_pin_t *oe;
    // shift register clear
    io_pin_t *srclr;
} snx4595_gpio_interface_t;

typedef struct {
    snx4595_interface_mode_t mode;
    union {
        serial_interface_t *serial;
        snx4595_gpio_interface_t *gpio;
        snx4595_interface_t *custom;
    };
} snx4595_interfaces_t;


typedef struct __snx4595 {
    snx4595_interfaces_t interface;
    snx4_chain_len_t chain_len;
    bit_order_t bit_order;
    byte_order_t byte_order;
    ticks_t wait_delay;
    snx4595_flags_t flags;
    // if true, flush the output after each write. if false, the output will only be flushed when snx4595_flush is called
    byte_t *value_cache;
#if OS_CAPS(CORE_ATOMIC)
    lock_t *lock;
#endif
    snx4_gpio_t *snx4;
} snx4595_t;

typedef struct {
    snx4_chain_len_t chain_len;
    bit_order_t bit_order;
    byte_order_t byte_order;
    ticks_t wait_delay;
    // if true, flush the output after each write. if false, the output will only be flushed when snx4595_flush is called
    bool auto_flush;
    bool invert_output;
    byte_t *value_cache;
    snx4_gpio_t *snx4;
#if OS_CAPS(CORE_ATOMIC)
    lock_config_t lock;
#endif
} snx4595_config_t;

#define SNx4595_CONFIG_DEFAULT \
    .chain_len = 1, \
    .wait_delay = 100, \
    .bit_order = SNx4595_DEFAULT_BIT_ORDER, \
    .byte_order = SNx4595_DEFAULT_BYTE_ORDER, \
    .auto_flush = true, \
    .value_cache = NULL, \
    LOCK_CONFIG_INC() \
    .snx4 = NULL
#define SNx4595_CONFIG(...) CONFIG(snx4595_config_t, SNx4595_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

#if HAL_CAPS(PIO)
snx4595_config_t snx4595_get_pio_defaults(pin_number_t pin_base);
#endif
#if HAL_CAPS(GPIO)
code_t snx4595_init(snx4595_t *self, snx4595_interfaces_t *interface, snx4595_config_t *config);
code_t snx4595_write_byte(snx4595_t *self, byte_t data);
code_t snx4595_write(snx4595_t *self, void *data, snx4_chain_len_t len);
code_t snx4595_flush(snx4595_t *self);
void snx4595_dispose(snx4595_t *self);

code_t snx4595_gpio_interface_init(snx4595_gpio_interface_t *self, snx4595_interfaces_t *interfaces,
    io_pin_t *ser, io_pin_t *rclk, io_pin_t *srclk, io_pin_t *oe, io_pin_t *srclr);

gpio_ctrl_t *snx4595_create_gpio(snx4595_t *self, bool active_high);
io_pin_t *snx4595_pin_create(snx4595_t *self, pin_number_t pin_num, bool active_high);
io_pin_t *snx4595_pin_create_range(snx4595_t *self, pin_number_t start_pin_num, 
    pin_number_t end_pin_num, bool active_high);
io_pin_t *snx4595_pin_create_all(snx4595_t *self, bool active_high);
code_t snx4595_pin_init_all(snx4595_t *self, bool active_high, io_pin_t out_pins[SNx4595_PIN_COUNT]);
code_t snx4595_pin_init_range(snx4595_t *self, pin_number_t start_pin_num, 
    pin_number_t end_pin_num, bool active_high, io_pin_t *out_pins);
code_t snx4595_pin_init(snx4595_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high);

#endif

#endif