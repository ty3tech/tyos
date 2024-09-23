#pragma once

#include "t3/core.h"
#include "t3/sys/core.h"
#include "t3/stream.h"

typedef unsigned int mod_id_t;

typedef enum {
    MOD_STATE_UNLOADED,
    MOD_STATE_INITIALIZED,
    MOD_STATE_RUNNING,
    MOD_STATE_PAUSED,
    MOD_STATE_HALTED,
} module_state_t;

typedef enum {
    MOD_REQ_GPIO,
    MOD_REQ_SPI,
    MOD_REQ_I2C,
    MOD_REQ_UART,
    MOD_REQ_ADC,
} module_requirement_type_t;

typedef struct __module_requirement {
    debug_name();
    id32_t req_id;
    module_requirement_type_t req_type;
    inst_num_t req_count;
    bool is_optional;
    inst_num_t *default_values;
    struct __module_requirement *sub_reqs;
} module_requirement_t;

typedef struct {
    id32_t req_id;
    inst_num_t *values;
} module_init_param_t;

typedef struct __module {
    mod_id_t id;
    debug_name();
    void *impl;
    struct __sys *sys;
    module_state_t state;
    module_requirement_t *requirements;
    code_t(*load)();
    code_t(*init)();
    code_t(*start)();
    code_t(*update)();
    code_t(*stop)();
    code_t(*get_comm_streams)(stream_t **send, stream_t **recv);
} module_t;

extern module_t *module_load();

void module_init(module_t *self, struct __sys *sys);
void module_start(module_t *self);
void module_update(module_t *self);
void module_stop(module_t *self);
code_t module_get_comm_streams(module_t *self, stream_t **send, stream_t **recv);