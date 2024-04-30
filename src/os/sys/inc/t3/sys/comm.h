#pragma once

#include "t3/events.h"
#include "t3/io/stream.h"
#include "t3/sys/core.h"


typedef enum {
    SYSCOMM_MSG_PING,
} syscomm_msg_type_t;


typedef unsigned int syscomm_msg_id_t;

typedef struct {
    stream_t *send;
    stream_t *recv;
    event_t on_msg_receive;
} syscomm_t;

typedef struct __syscomm_msg {
    system_id_t sys_id;
    syscomm_msg_id_t id;
    syscomm_msg_type_t type;
    time_base_t timestamp;
    size_t size;
    bytes_t (*serialize)(struct __syscomm_msg *msg);
    void *impl;
} syscomm_msg_t;

typedef struct {
    syscomm_msg_t base;
    unsigned int ping_cnt;
} syscomm_msg_ping_t;


void sys_comm_init(syscomm_t *comm, stream_t *send, stream_t *recv);
void sys_comm_msg_init(syscomm_msg_t *msg, void *impl, syscomm_msg_id_t id, syscomm_msg_type_t type, size_t size, bytes_t (*serialize)(syscomm_msg_t *msg));
code_t sys_comm_send(syscomm_t *comm, syscomm_msg_t *msg);
code_t sys_comm_receive(syscomm_t *comm);
code_t sys_comm_msg_received(syscomm_t *comm, syscomm_msg_t *msg);
