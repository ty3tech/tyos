#pragma once


#include "t3/sys/comm.h"


typedef enum {
    PROP_READ = 1,
    PROP_WRITE = 2,
    PROP_BIND = 4,
    PROP_RESET = 8,
    PROP_SAVE = 16,
} prop_action_t;

typedef struct {
    char *name;
    datatype_t datatype;
    void *value;
    prop_action_t actions;
} prop_t;

typedef struct {
    syscomm_msg_t base;
    len_t prop_count;
    prop_t *props;
} syscomm_msg_get_props_t;


void sys_comm_msg_get_props_req(syscomm_msg_get_props_t *self);
void sys_comm_msg_get_props_rsp(syscomm_msg_get_props_t *self, int prop_cnt, 
    prop_t *props);