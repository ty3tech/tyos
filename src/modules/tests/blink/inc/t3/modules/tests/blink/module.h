#pragma once

#include "t3/modules/tests/blink/config.h"
#include "t3/sys/modules.h"
#include "t3/io/pins.h"
#include "t3/sys/kernel.h"
#include "t3/io/board.h"
#include "t3/io/gpio.h"




typedef enum {
    BLINK_REQ_LED,
} blink_requirements_t;


typedef struct {
    module_t base;
    io_pin_t *blink_pin;
} blink_mod_t;


extern blink_mod_t blink_mod;




code_t blink_start();
code_t blink_stop();
code_t blink_get_streams(stream_t **send, stream_t **recv);
code_t blink_update();
code_t blink_init();