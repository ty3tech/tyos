#pragma once


typedef uint8_t snx4_chain_len_t;

// TODO: replace per-ic mode with this general mode?
// TODO: is snx4 the most appropriate prefix for these? or something geared toward shift registers?
typedef enum {
    SNx4_MODE_UNKNOWN,
    SNx4_MODE_PINS,
    SNx4_MODE_SPI,
    SNx4_MODE_PIO,
} snx4_mode_t;