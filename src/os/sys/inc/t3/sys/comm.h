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

typedef id32_t *syscomm_msg_type_t;
typedef id32_t syscomm_msg_id_t;

#define SYSCOMM_MSG_NONE 0

typedef code_t (*syscomm_msg_serializer_t)(void *impl, serializer_t *serializer);
typedef code_t (*syscomm_msg_deserializer_t)(struct __syscomm_msg *msg, serializer_t *serializer);
typedef serialized_fields_t *(*syscomm_msg_get_fields_t)(struct __syscomm_msg *msg);
typedef code_t (*syscomm_msg_dispose_t)(struct __syscomm_msg *msg);


typedef struct {
    stream_t *send;
    stream_t *recv;
    event_t on_msg_receive;
    serializer_t msg_serializer;
    event_manager_t rx_events;
    bool use_irq_receive;
} syscomm_t;

typedef struct __syscomm_msg {
    syscomm_msg_type_t type;
    system_id_t src_sys_id;
    system_id_t dst_sys_id;
    syscomm_msg_id_t id;
    ticks_t timestamp;
    bool is_response;
    void *impl;
} syscomm_msg_t;

typedef struct {
    syscomm_msg_type_t msg_type;
    size_t size;
    bool size_variable;
    syscomm_msg_serializer_t serialize;
    syscomm_msg_deserializer_t deserialize;
    syscomm_msg_get_fields_t get_fields;
    syscomm_msg_dispose_t dispose;
} syscomm_msg_def_t;


void sys_comm_init(syscomm_t *comm);
code_t sys_comm_add_module(syscomm_t *comm, module_t *module, stream_t *send, stream_t *recv);
void sys_comm_msg_init(syscomm_msg_t *msg, syscomm_msg_type_t type, void *impl);
code_t sys_comm_send(syscomm_t *comm, syscomm_msg_t *msg);
code_t sys_comm_req(syscomm_t *comm, syscomm_msg_t *msg);
code_t sys_comm_rsp(syscomm_t *comm, syscomm_msg_t *msg);
code_t sys_comm_receive(syscomm_t *comm);
code_t sys_comm_update(syscomm_t *comm);
code_t sys_comm_msg_received(syscomm_t *comm, syscomm_msg_t *msg);
bytes_t *syscomm_msg_serialize(syscomm_msg_t *msg, serializer_t *serializer);
syscomm_msg_t *syscomm_msg_deserialize(serializer_t *serializer);
void sys_comm_handle_msg(syscomm_msg_type_t type, event_callback_d handler);
code_t sys_comm_msg_register(syscomm_msg_def_t *def, void *impl);
syscomm_msg_def_t *sys_comm_msg_get_def(syscomm_msg_type_t type);


#include "t3/sys/messages.h"
