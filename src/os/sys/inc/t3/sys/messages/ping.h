#pragma once


#include "t3/sys/comm.h"

extern runtime_info_t syscomm_msg_ping_runtime;

typedef struct {
    syscomm_msg_t base;
    unsigned int ping_cnt;
} syscomm_msg_ping_t;


void sys_comm_msg_ping_init(syscomm_msg_ping_t *self, unsigned int ping_cnt);
// syscomm_msg_ping_t *syscomm_msg_ping_deserialize(syscomm_msg_t *base, serializer_t *serializer);