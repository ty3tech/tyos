#pragma once

#include "t3/modules/tsh/t3_config.h"
#include "t3/core.h"
#include "ids.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/messages.h"
#include "t3/modules/tsh/core.h"
#include "t3/modules/tsh/fs.h"


#define TSH_CLI_UART_INST 1
#define TSH_CLI_UART_TX 8
#define TSH_CLI_UART_RX 9
#define TSH_CLI_UART_BAUD 115200
// echo what is typed and handle backspace. turn off when only programs talk to tsh.
#define TSH_CLI_ECHO true
// printed when tsh is ready for the next line. NULL for none.
#define TSH_CLI_PROMPT "> "


typedef struct {
    module_t base;
} tsh_module_t;


extern tsh_module_t tsh;


code_t tsh_init();
code_t tsh_get_streams(stream_t **send, stream_t **recv);
code_t tsh_start();
code_t tsh_enable(bool enabled);
code_t tsh_update();
code_t tsh_stop();
code_t tsh_dispose();
