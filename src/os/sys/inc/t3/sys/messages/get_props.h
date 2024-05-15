#pragma once


#include "t3/sys/comm.h"
#include "t3/props.h"



typedef struct {
    syscomm_msg_t base;
    len_t group_count;
    len_t prop_count;
    prop_group_t *groups;
    prop_t *props;
} syscomm_msg_get_props_t;


void sys_comm_msg_get_props_req(syscomm_msg_get_props_t *self);
void sys_comm_msg_get_props_rsp(syscomm_msg_get_props_t *self, int grp_cnt, 
    prop_group_t *groups, int prop_cnt, prop_t *props);