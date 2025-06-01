#pragma once


#include "t3/core.h"


typedef struct __shift_reg shift_reg_t;

typedef bool (*shift_reg_cap_handler_t)(shift_reg_t *self);

typedef enum {
    SHIFT_REG_DIR_IN,
    SHIFT_REG_DIR_OUT,
} shift_reg_dir_t;

typedef struct {
    bit_order_t bit_order;
    byte_order_t byte_order;
} mem_layout_t;

typedef enum {
    SHIFT_REG_CAPS_NONE = 0,
    SHIFT_REG_CAPS_READ = 1,
    SHIFT_REG_CAPS_WRITE = 2,
    SHIFT_REG_CAPS_SET_DIR = 4,
    SHIFT_REG_CAPS_GET_DIR = 8,
    SHIFT_REG_CAPS_INTERRUPT = 16,
    SHIFT_REG_CAPS_PULL_UP = 32,
    SHIFT_REG_CAPS_PULL_DOWN = 64,
} shift_reg_caps_t;

// TODO: use this as an interface for accessing shift registers
typedef struct __shift_reg {
    shift_reg_caps_t caps;
    shift_reg_cap_handler_t can_read;
    shift_reg_cap_handler_t can_write;
    shift_reg_cap_handler_t can_chain;
    shift_reg_cap_handler_t can_interrupt;
    mem_layout_t read_layout;
    bit_order_t write_bit_order;
    bit_order_t read_bit_order;
    mem_layout_t (*get_mem_layout)(shift_reg_t *self, shift_reg_dir_t dir);
    code_t (*read_bytes)(shift_reg_t *self, void *out_data, slen_t byte_count);
    code_t (*read_bits)(shift_reg_t *self, void *out_data, sindex_t start_bit, sindex_t end_bit);
    code_t (*write_bytes)(shift_reg_t *self, void *data, slen_t byte_count);
    code_t (*write_bits)(shift_reg_t *self, void *data, sindex_t start_bit, sindex_t end_bit);
    code_t (*get_stream)(shift_reg_t *self, bool can_read, bool can_write);
} shift_reg_t;