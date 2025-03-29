#pragma once

#include "t3/modules/TEMPLATE/t3_config.h"
#include "t3/core.h"
#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/os.h"
#include "t3/sys/modules.h"
#include "t3/sys/messages.h"

typedef struct {
    module_t base;
} template_module_t;


extern template_module_t template_mod;


code_t template_init();
code_t template_get_streams(stream_t **send, stream_t **recv);
code_t template_start();
code_t template_enable(bool enabled);
code_t template_update();
code_t template_stop();
code_t template_dispose();
