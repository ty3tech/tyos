#pragma once


#include "t3/sys/core.h"
#include "t3/io/irq.h"
#include "t3/containers/list.h"
#include "t3/containers/pool.h"


#define ACTOR_MSG_SIZE 16


typedef unsigned char actor_queue_flags_t;
typedef unsigned char actor_msg_flags_t;

#define ACTOR_MSG_FLAG_ALLOCD 0x01


#define ACTOR_QUEUE_FLAG_ACTIVE 0x01
#define ACTOR_QUEUE_FLAG_HARDWARE 0x02

#define LIST_ITEM_FLAG_ACTOR LIST_ITEM_FLAG_CUSTOM << 0

struct __actor;


typedef struct {
    actor_msg_flags_t flags;
} actor_msg_t;


typedef struct {
    linked_list_t list;
    struct __actor **subscribers;
    actor_queue_flags_t flags;
    irq_t *irq;
    priority_t priority;
} actor_queue_t;

typedef struct __actor {
    actor_queue_t *queue;
} actor_t;

