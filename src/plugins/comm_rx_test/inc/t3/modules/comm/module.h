#pragma once

#include "t3/core.h"
#include "t3/log.h"
#include "t3/sys/os.h"
#include "t3/sys/modules.h"
#include "t3/hal/spi.h"
#include "t3/io/spi.h"
#include "t3/sys/proc.h"


typedef struct {
    module_t base;
    uart_t *uart;
    spi_t *spi_tx;
    spi_t *spi_rx;
    io_pin_t *cs;
    proc_t proc_rx;
} comm_module_t;


extern comm_module_t mod;


void comm_init();
code_t comm_get_streams(stream_t **send, stream_t **recv);
void comm_start();
void comm_update();