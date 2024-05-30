#pragma once


#include "t3/sys/comm.h"

extern runtime_info_t syscomm_msg_TEMPLATE_runtime;

typedef struct {
    syscomm_msg_t base;
    int TEMPLATE_FIELD;
} syscomm_msg_TEMPLATE_t;


void sys_comm_msg_TEMPLATE_init(syscomm_msg_TEMPLATE_t *self, int FIELD);