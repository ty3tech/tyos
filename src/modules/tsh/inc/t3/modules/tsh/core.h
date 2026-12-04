#pragma once


#include "t3_common.h"
#include "t3/cli.h"
#include "t3/core/log.h"
#include "t3/cli.h"
#include "t3/core/stream.h"
#include "t3/core/events.h"
#include "t3/core/mem.h"
#include "t3/io/storage.h"
#include "t3/io/fs.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"


typedef struct {
    cli_t cli;
    ticks_t session_start;
    ticks_t last_received;
    hashtable_t state;
} tsh_session_t;


extern tsh_session_t sh_local;