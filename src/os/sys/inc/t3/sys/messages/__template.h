#pragma once


#include "t3/sys/comm.h"

#define SYSCOMM_MSG_TEMPLATE 99999

typedef struct {
    syscomm_msg_t base;
    int TEMPLATE_FIELD;
} syscomm_msg_TEMPLATE_t;


void sys_comm_msg_TEMPLATE_init(syscomm_msg_TEMPLATE_t *self, int FIELD);