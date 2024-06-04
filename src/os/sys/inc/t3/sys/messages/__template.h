#pragma once


#include "t3/sys/comm.h"

extern runtime_info_t syscomm_msg_TEMPLATE_runtime;

typedef struct {
    syscomm_msg_t base;
    int TEMPLATE_FIELD;
    long *ARRAY_FIELD;
} syscomm_msg_TEMPLATE_t;


syscomm_msg_TEMPLATE_t *syscomm_msg_TEMPLATE_req_create(int TEMPLATE_FIELD);
void syscomm_msg_TEMPLATE_req_init(syscomm_msg_TEMPLATE_t *self, int TEMPLATE_FIELD);
void syscomm_msg_TEMPLATE_rsp_init(syscomm_msg_TEMPLATE_t *self, int TEMPLATE_FIELD);
