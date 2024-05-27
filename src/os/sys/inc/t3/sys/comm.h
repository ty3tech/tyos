#pragma once

#include "ids.h"
#include "t3/events.h"
#include "t3/time.h"
#include "t3/serialization.h"
#include "t3/stream.h"
#include "t3/sys/core.h"
#include "t3/sys/modules.h"


#define SYSCOMM_MSG_CTOR_PRI 2000


// typedef enum {
//     SYSCOMM_MSG_NONE,
//     SYSCOMM_MSG_PING,
//     #include "t3/sys/messages/__generated.h",
//     SYSCOMM_MSG_UNKNOWN,
// } syscomm_msg_type_t;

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
    event_t on_msg_receive;
    event_manager_t rx_events;
    bool use_irq_receive;
} syscomm_t;

typedef struct __syscomm_msg {
    system_id_t src_sys_id;
    system_id_t dst_sys_id;
    syscomm_msg_id_t id;
    syscomm_msg_type_t type;
    ticks_t timestamp;
    bool is_response;
} syscomm_msg_t;

typedef struct {
    runtime_info_t runtime;
    syscomm_msg_type_t *msg_type;
    len_t size;
    bool size_variable;
    syscomm_msg_get_fields_t get_fields;
    syscomm_msg_dispose_t dispose;
} syscomm_msg_def_t;


void syscomm_init(syscomm_t *comm);
code_t syscomm_add_module(syscomm_t *comm, module_t *module, stream_t *send, stream_t *recv);
void syscomm_msg_init(syscomm_msg_t *msg, syscomm_msg_type_t type);
// code_t syscomm_send(syscomm_t *comm, syscomm_msg_t *msg);
code_t syscomm_req(syscomm_t *comm, syscomm_msg_t *msg);
code_t syscomm_rsp(syscomm_t *comm, syscomm_msg_t *msg);
// code_t __syscomm_receive(syscomm_t *comm);
code_t syscomm_update(syscomm_t *comm);
code_t sys_comm_msg_received(syscomm_t *comm, syscomm_msg_t *msg);
// bytes_t *syscomm_msg_serialize(syscomm_msg_t *msg, serializer_t *serializer);
// syscomm_msg_t *syscomm_msg_deserialize(serializer_t *serializer);
void syscomm_msg_handler(syscomm_msg_type_t *type, event_callback_d handler);
code_t syscomm_msg_register_def(syscomm_msg_def_t *def);
syscomm_msg_def_t *syscomm_msg_get_def(syscomm_msg_type_t type);
code_t syscomm_ack(syscomm_t *comm, syscomm_msg_t *msg);


#include "t3/sys/messages.h"
