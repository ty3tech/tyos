#pragma once


#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/io/spi.h"

typedef enum {
    SNx4165_MODE_UNKNOWN,
    SNx4165_MODE_PINS,
    SNx4165_MODE_SPI,
    SNx4165_MODE_PIO,
} snx4165_mode_t;

typedef struct {
    io_pin_t *ser;
    io_pin_t *clk;
    io_pin_t *clk_inh;
    io_pin_t *sh_ld;
    io_pin_t *qh;
} snx4165_pin_config_t;


typedef union {
    snx4165_pin_config_t pins;
    spi_t *spi;
} snx4165_config_t;

typedef struct {
    snx4165_mode_t mode;
    len_t chain_length;
    bit_order_t bit_order;
    snx4165_config_t config;
    byte_t *data;
} snx4165_t;


code_t snx4165_init(snx4165_t *self, snx4165_mode_t mode, len_t chain_length, snx4165_config_t config);
byte_t snx4165_read_byte(snx4165_t *self);
code_t snx4165_read(snx4165_t *self, void *out_data, len_t len);