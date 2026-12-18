#pragma once


#include "t3/modules/tsh/core.h"
#include "t3/sys/modules.h"


// run and kill
typedef struct {
    cli_cmd_t *cmd;
    char *name;
    // `run NAME &`
    bool background;
} sys_cmd_run_t;

typedef struct {
    cli_cmd_t *cmd;
} sys_cmd_lsmod_t;


extern const cli_cmd_info_t sys_run_cmd_info;
extern const cli_cmd_info_t sys_kill_cmd_info;
extern const cli_cmd_info_t sys_lsmod_cmd_info;
