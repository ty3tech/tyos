#pragma once


#include "t3/core.h"
#include "t3/ic/io/snx4.h"
#include "t3/io/pins.h"
#include "t3/io/spi.h"


#if OS_CAPS(IC_SNx4, IC_SNx4165)


#define SNx4165_PIN_COUNT 8
// TODO: find out what this is
#define SNx4165_MAX_CHAIN_LEN 4

typedef enum {
    SNx4165_MODE_UNKNOWN,
#if HAL_CAPS(GPIO)
    SNx4165_MODE_PINS,
#endif
#if HAL_CAPS(IO_SPI)
    SNx4165_MODE_SPI,
#endif
#if HAL_CAPS(PIO)
    SNx4165_MODE_PIO,
#endif
} snx4165_mode_t;

#if HAL_CAPS(GPIO)
typedef struct {
    io_pin_t *ser;
    io_pin_t *clk;
    io_pin_t *clk_inh;
    io_pin_t *sh_ld;
    io_pin_t *qh;
    bool invert_qh;
} snx4165_pin_config_t;
#endif


typedef union {
#if HAL_CAPS(GPIO)
    snx4165_pin_config_t pins;
#endif
#if HAL_CAPS(IO_SPI)
    spi_t *spi;
#endif
} snx4165_config_t;

typedef struct __snx4165 {
    snx4165_mode_t mode;
    snx4_chain_len_t chain_length;
    bit_order_t bit_order;
    byte_order_t byte_order;
    snx4165_config_t config;
    snx4_gpio_t *snx4;
} snx4165_t;


code_t snx4165_init(snx4165_t *self, snx4165_mode_t mode, snx4_chain_len_t chain_length, snx4165_config_t config);
byte_t snx4165_read_byte(snx4165_t *self);
code_t snx4165_read(snx4165_t *self, void *out_data, snx4_chain_len_t len);

#if HAL_CAPS(GPIO)
io_pin_t *snx4165_pin_create(snx4165_t *self, pin_number_t pin_num, bool active_high);
code_t snx4165_pin_init(snx4165_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high);
#endif


#endif
