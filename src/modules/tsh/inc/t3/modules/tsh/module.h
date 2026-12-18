#pragma once

#include "t3/modules/tsh/t3_config.h"
#include "t3/core.h"
#include "ids.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/messages.h"
#include "t3/modules/tsh/core.h"
#include "t3/modules/tsh/fs.h"
#include "t3/modules/tsh/sys.h"


#define TSH_CLI_UART_INST 1
#define TSH_CLI_UART_TX 8
#define TSH_CLI_UART_RX 9
#define TSH_CLI_UART_BAUD 115200
// echo what is typed and handle backspace. turn off when only programs talk to tsh.
#define TSH_CLI_ECHO true
// printed when tsh is ready for the next line. NULL for none.
#define TSH_CLI_PROMPT "> "


// The state of the module. Handlers get it through `self->impl`, not through a global.
typedef struct {
    module_t base;
    cli_reader_t cli_reader;
    cli_writer_t cli_writer;
    // set once the cli is set up, tsh_update() polls it from then on
    bool cli_ready;
    // the session of the local terminal
    tsh_session_t *session;
} tsh_module_t;


extern tsh_module_t tsh;


code_t tsh_init(module_t *self, module_reg_t *reg);
code_t tsh_get_streams(module_t *self, stream_t **send, stream_t **recv);
code_t tsh_start(module_t *self);
code_t tsh_enable(module_t *self, bool enabled);
code_t tsh_update(module_t *self);
code_t tsh_stop(module_t *self);
code_t tsh_dispose(module_t *self);
