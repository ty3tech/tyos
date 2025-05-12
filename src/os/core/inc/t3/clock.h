#pragma once


#include "t3/core.h"
#include "t3/core/time.h"


#if OS_CAPS(CORE_CLOCK)

typedef enum {
    CLK_TYPE_HW,
    CLK_TYPE_SW,
} clk_type_t;

typedef enum {
    CLK_STATE_STOPPED,
    CLK_STATE_RUNNING,
    CLK_STATE_PAUSED,
} clk_state_t;

typedef struct {
    debug_name();
    inst_num_t inst_num;
    clk_type_t type;
    clk_state_t state;
    freq_base_t base_freq_hz;
    float clk_div;
    bool is_enabled;
    impl_t impl;
} clk_t;


code_t clk_init(clk_t *self, clk_type_t type, freq_base_t base_freq_hz);
code_t clk_start(clk_t *self);
code_t clk_stop(clk_t *self);
code_t clk_pause(clk_t *self, bool is_paused);
code_t clk_set_freq(clk_t *self, freq_base_t freq_hz);
code_t clk_set_div(clk_t *self, float div);
freq_base_t clk_get_freq(clk_t *self);

#endif