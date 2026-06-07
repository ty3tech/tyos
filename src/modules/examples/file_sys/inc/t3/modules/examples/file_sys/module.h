#pragma once

#include "t3/modules/examples/file_sys/t3_config.h"
#include "t3/core.h"
#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/messages.h"
#include "t3/core/stream.h"
#include "t3/cli.h"


typedef struct {
    module_t base;
    cli_reader_t cli_reader;
    cli_writer_t cli_writer;
    cli_t cli;
} file_sys_module_t;


extern file_sys_module_t file_sys_mod;


code_t file_sys_init();
code_t file_sys_get_streams(stream_t **send, stream_t **recv);
code_t file_sys_start();
code_t file_sys_update();
code_t file_sys_stop();
code_t file_sys_dispose();
code_t file_sys_enable(bool enabled);
