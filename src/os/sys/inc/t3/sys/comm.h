#pragma once

#include "ids.h"
#include "t3/core/events.h"
#include "t3/core/time.h"
#include "t3/runtime.h"
#include "t3/serialization.h"
#include "t3/core/stream.h"
#include "t3/sys/core.h"
#include "t3/sys/modules.h"


#if OS_CAPS(SYS_SYSCOM)


#define SYSCOMM_MSG_CTOR_PRI 2000
// #define REQUIRE_ACKS

struct __syscomm_msg;

typedef id32_t syscomm_msg_type_t;
typedef id32_t syscomm_msg_id_t;

#define SYSCOMM_MSG_NONE 0

typedef code_t (*syscomm_msg_serializer_t)(void *impl, serializer_t *serializer);
typedef code_t (*syscomm_msg_deserializer_t)(struct __syscomm_msg *msg, serializer_t *serializer);
typedef serialized_fields_t *(*syscomm_msg_get_fields_t)(struct __syscomm_msg *msg);
typedef code_t (*syscomm_msg_dispose_t)(struct __syscomm_msg *msg);

extern int (*syscomm_msg_type_comparer)(void *a, void *b);

typedef struct {
    stream_t *send;
    stream_t *recv;
#if OS_CAPS(CORE_EVENTS)
    event_t on_msg_receive;
    event_manager_t rx_events;
#endif
    bool use_irq_receive;
} syscomm_t;

typedef struct __syscomm_msg {
    system_id_t src_sys_id;
    system_id_t dst_sys_id;
    syscomm_msg_id_t id;
    syscomm_msg_type_t type;
    ticks_t timestamp;
    bool is_response;
    bool was_allocated; // TODO: rename to is_allocated
} syscomm_msg_t;

typedef struct {
    runtime_info_t *runtime;
    const syscomm_msg_type_t *msg_type;
    const char *name; // for debugging
#ifdef REQUIRE_ACKS
    bool requires_ack;
#endif
} syscomm_msg_def_t;


extern runtime_info_t syscomm_msg_runtime;


void syscomm_init(syscomm_t *comm);
code_t syscomm_add_module(syscomm_t *comm, module_t *module, stream_t *send, stream_t *recv);
void syscomm_msg_init(syscomm_msg_t *msg, syscomm_msg_type_t type);
const char *syscomm_msg_name(syscomm_msg_type_t type);
code_t syscomm_req(syscomm_t *comm, syscomm_msg_t *msg);
code_t syscomm_rsp(syscomm_t *comm, syscomm_msg_t *msg);
code_t syscomm_rsp_error(syscomm_msg_t *req_msg, code_t error_code, char *error_msg);
code_t syscomm_update(syscomm_t *comm);
code_t syscomm_msg_received(syscomm_t *comm, syscomm_msg_t *msg);
#if OS_CAPS(CORE_EVENTS)
void syscomm_reg_msg_handler(const syscomm_msg_type_t *type, event_handler_t handler);
#endif
code_t syscomm_msg_register_def(syscomm_msg_def_t *def);
syscomm_msg_def_t *syscomm_msg_get_def(syscomm_msg_type_t type);
code_t syscomm_ack(syscomm_t *comm, syscomm_msg_t *msg);
void *syscomm_error_msg_handler(syscomm_msg_t *msg, code_t error_code, char *error_msg, syscomm_msg_id_t req_msg_id);


#include "t3/sys/messages.h"

#endif