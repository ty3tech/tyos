#pragma once

#include "t3/sys/modules.h"
#include "t3/sys/proc.h"

#define ANALYZER_PROC_ID 0xdeadbeef

typedef struct {
    module_t base;
    proc_t analyzer_proc;
} digihell_module_t;


extern digihell_module_t mod;


void digihell_init();
code_t digihell_get_streams(stream_t **send, stream_t **recv);
void digihell_start();
void digihell_update();
void digihell_stop();
