#pragma once

#include "t3/modules/examples/lvglex/t3_config.h"
#include "t3/core.h"
#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/os.h"
#include "t3/sys/modules.h"
#include "t3/sys/messages.h"
#include "t3/ic/displays/display_mgr.h"

typedef struct {
    module_t base;
    display_mgr_t display_mgr;
} lvglex_module_t;


extern lvglex_module_t lvglex_mod;


code_t lvglex_init();
code_t lvglex_get_streams(stream_t **send, stream_t **recv);
code_t lvglex_start();
code_t lvglex_enable(bool enabled);
code_t lvglex_update();
code_t lvglex_stop();
code_t lvglex_dispose();
