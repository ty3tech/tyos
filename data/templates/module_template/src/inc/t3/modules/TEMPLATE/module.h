#pragma once

#include "t3/core.h"
#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/messages.h"
#include "t3/sys/proc.h"

// The state of the module goes in here. Handlers get it through `self->impl`
// (`template_module_t *mod = self->impl;`), not through global variables, so that the
// module can run as more than one instance.
typedef struct {
    module_t base;
} template_module_t;


extern template_module_t template_mod;


code_t template_init(module_t *self, module_reg_t *reg);
code_t template_get_streams(module_t *self, stream_t **send, stream_t **recv);
code_t template_start(module_t *self);
code_t template_enable(module_t *self, bool enabled);
code_t template_update(module_t *self);
code_t template_stop(module_t *self);
code_t template_dispose(module_t *self);
