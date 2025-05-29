#pragma once


#include "t3/core.h"
#include "t3/ic/io/snx4.h"
#include "t3/io/pins.h"
#include "t3/io/spi.h"


#if OS_CAPS(IC_SNx4165)


#define SNx4165_PIN_COUNT 8
// data_order_t: bits are shifted out from H to A, so if H is considered the MSB, then that would be the bit order
#define SNx4165_DEFAULT_BIT_ORDER (BIT_ORDER_MSB)
// data_order_t: bytes represent a single snx4165 IC, so if you have 2 IC's chained together, you will have 2 bytes of output
// the order of the bytes as they are read is the first IC in the chain will be read first (i.e. index 0), 
// so if natural byte order is used, this will be considered BYTE_ORDER_LSB.
#define SNx4165_DEFAULT_BYTE_ORDER (BYTE_ORDER_LSB)
// TODO: find out what this is
#define SNx4165_MAX_CHAIN_LEN 4
#define SNx4165_MIN_VREF 2.0
#define SNx4165_MAX_VREF 6.0
#define SNx4165_MIN_CLK_HZ FREQ_MHZ(4.2)
#define SNx4165_CLK_HZ_4_5V FREQ_MHZ(21.0)
#define SNx4165_MAX_CLK_HZ FREQ_MHZ(25.0)


typedef struct __snx4165 snx4165_t;


typedef struct {
    impl_t impl;
    code_t (*load_pins)(snx4165_t *self);
    code_t (*shift_pins)(snx4165_t *self);
    bool (*read_bit)(snx4165_t *self);
    code_t (*end_read)(snx4165_t *self);
    code_t (*read)(snx4165_t *self, void *out_data, snx4_chain_len_t len);
} snx4165_interface_t;

typedef enum {
    SNx4165_INTERFACE_MODE_UNKNOWN,
    SNx4165_INTERFACE_MODE_GPIO,
    SNx4165_INTERFACE_MODE_SERIAL,
    SNx4165_INTERFACE_MODE_CUSTOM,
} snx4165_interface_mode_t;

#if HAL_CAPS(GPIO)
typedef struct {
    snx4165_interface_t base;
    io_pin_t *clk;
    io_pin_t *clk_inh;
    io_pin_t *sh_ld;
    io_pin_t *qh;
} snx4165_gpio_interface_t;
#endif

typedef struct {
    snx4165_interface_mode_t mode;
    union {
        serial_interface_t *serial;
        snx4165_gpio_interface_t *gpio;
        snx4165_interface_t *custom;
    };
} snx4165_interfaces_t;

typedef struct __snx4165 {
    snx4165_interfaces_t interface;
    // the number of snx4165 IC's that are chained together, each producing 8-bits of output.
    snx4_chain_len_t chain_len;
    // determines the bit order of each byte that is read in. parallel inputs are labelled A-H.
    // default shift direction is from H-A, which will be considered BIT_ORDER_LSB. 
    // if you want the bits ordered from A-H, select BIT_ORDER_MSB
    bit_order_t bit_order;
    // if more than one snx4165 are chained, this determines the order of the bytes that are read.
    // default order is the first chip in the chain will be read first (i.e. index 0), which will be considered BYTE_ORDER_LSB.
    // if you want the reverse, first in the chain produces the last byte, select BYTE_ORDER_MSB.
    byte_order_t byte_order;
    // true to invert the bit output, 0's -> 1's and 1's -> 0's. by default, the secondary serial output (^QH)
    // produces the inverse of the primary output (QH). setting this true will reverse that default.
    ticks_t wait_delay;
    bool invert_output;
    // snx4165_config_t config;
    snx4_gpio_t *snx4;
    byte_t *value_cache;
} snx4165_t;

typedef struct {
    // the number of snx4165 IC's that are chained together, each producing 8-bits of output.
    snx4_chain_len_t chain_len;
    // determines the bit order of each byte that is read in. parallel inputs are labelled A-H.
    // default shift direction is from H-A, which will be considered BIT_ORDER_LSB. 
    // if you want the bits ordered from A-H, select BIT_ORDER_MSB
    bit_order_t bit_order;
    // if more than one snx4165 are chained, this determines the order of the bytes that are read.
    // default order is the first chip in the chain will be read first (i.e. index 0), which will be considered BYTE_ORDER_LSB.
    // if you want the reverse, first in the chain produces the last byte, select BYTE_ORDER_MSB.
    byte_order_t byte_order;
    // true to invert the bit output, 0's -> 1's and 1's -> 0's. by default, the secondary serial output (^QH)
    // produces the inverse of the primary output (QH). setting this true will reverse that default.
    ticks_t wait_delay;
    bool invert_output;
    byte_t *value_cache;
    snx4_gpio_t *snx4;
} snx4165_config_t;

#define SNx4165_CONFIG_DEFAULT \
    .chain_len = 1, \
    .bit_order = SNx4165_DEFAULT_BIT_ORDER, \
    .byte_order = SNx4165_DEFAULT_BYTE_ORDER, \
    .wait_delay = 100, \
    .invert_output = false, \
    .value_cache = NULL, \
    .snx4 = NULL
#define SNx4165_CONFIG(...) CONFIG(snx4165_config_t, SNx4165_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


code_t snx4165_init(snx4165_t *self, snx4165_interfaces_t *interface, snx4165_config_t *config);
byte_t snx4165_read_byte(snx4165_t *self);
code_t snx4165_read(snx4165_t *self, void *out_data, snx4_chain_len_t len);

code_t snx4165_gpio_interface_init(snx4165_gpio_interface_t *self, snx4165_interfaces_t *interfaces,
    io_pin_t *clk, io_pin_t *sh_ld, io_pin_t *qh, io_pin_t *clk_inh);

// TODO: this should be private, but we need to sync pin values after reading in the PIO interface
code_t __snx4165_sync_pin_values(snx4165_t *self);

#if OS_CAPS(IO_GPIO)
io_pin_t *snx4165_pin_create(snx4165_t *self, pin_number_t pin_num, bool active_high);
code_t snx4165_pin_init(snx4165_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high);
#endif


#endif
