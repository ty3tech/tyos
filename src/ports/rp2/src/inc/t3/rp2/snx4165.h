#pragma once

#include "t3/rp2/core.h"
#include "t3/io/board.h"
#include "t3/sys/kernel.h"
#include "t3/rp2/board.h"
#include "t3/ic/io/snx4165.h"

#if HAL_CAPS(PIO)
#if OS_CAPS(IC_SNx4165)

typedef struct {
    snx4165_interface_t base;
    snx4165_t *snx4165;
    pio_inst_t *pio_inst;
    uint offset;
    event_t on_changed;
    byte_t value_cache[4];
} snx4165_pio_interface_t;

typedef struct {
    snx4165_interfaces_t *interfaces;
    snx4165_t *snx4165;
    pio_inst_t *pio_inst;
    uint8_t sm_num;
    uint8_t chain_len;
    inst_num_t base_pin_num;
    io_pin_t *base_pin;
    uint8_t shift_mask;
    uint8_t pulse_mask;
    uint8_t read_mask;
    uint32_t shift_clk_hz;
    slen_t irq_num;
    // if true, will only run once per read operation, otherwise will run continuously in a loop
    // triggering an interrupt after each read operation.
    bool single_shot;
    float clk_div;
} snx4165_pio_interface_config_t;
#define SNx4165_PIO_INTERFACE_CONFIG_DEFAULT \
    .interfaces = NULL, \
    .snx4165 = NULL, \
    .pio_inst = NULL, \
    .sm_num = 0, \
    .chain_len = 1, \
    .base_pin_num = 0, \
    .base_pin = NULL, \
    .irq_num = 0, \
    .shift_clk_hz = FREQ_KHZ(100), \
    .single_shot = false, \
    .read_mask = 0x00, \
    .shift_mask = 0x00, \
    .pulse_mask = 0x00, \
    .clk_div = 1.0f
#define SNx4165_PIO_INTERFACE_CONFIG(...) CONFIG(snx4165_pio_interface_config_t, SNx4165_PIO_INTERFACE_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


code_t snx4165_pio_interface_init(snx4165_pio_interface_t *self, snx4165_pio_interface_config_t *config);
code_t snx4165_pio_interface_read(snx4165_pio_interface_t *self, uint32_t value[4]);

#endif
#endif
