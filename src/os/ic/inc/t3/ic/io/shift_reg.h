#pragma once


#include "t3/core.h"

// TODO: use this as an interface for accessing shift registers
typedef struct {
    bool can_read;
    bool can_write;
    bool can_chain;
    bool can_interrupt;
    bit_order_t write_bit_order;
    bit_order_t read_bit_order;
} shift_reg_t;