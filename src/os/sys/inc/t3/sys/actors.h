#pragma once


#include "t3/sys/core.h"
#include "t3/sys/kernel.h"
#include "t3/io/irq.h"
#include "t3/io/board.h"
#include "t3/containers/linklist.h"


#if OS_CAPS(SYS_ACTORS)


#define ACTOR_MSG_SIZE 16


typedef unsigned char actor_queue_flags_t;
typedef unsigned char actor_msg_flags_t;


#define ACTOR_QUEUE_FLAG_ACTIVE (CONTAINER_FLAG_CUSTOM << 0)
#define ACTOR_QUEUE_FLAG_HARDWARE (CONTAINER_FLAG_CUSTOM << 0)

#define LIST_ITEM_FLAG_ACTOR (LIST_ITEM_FLAG_CUSTOM << 0)

struct __actor;


typedef struct {
    actor_msg_flags_t flags;
} actor_msg_t;

typedef struct {
    actor_msg_t base;
    irq_type_t irq_type;
    void *hw;
} hw_irq_msg_t;


typedef union {
    irq_t *irq;
    event_t *event;
} actor_queue_source_t;

typedef struct {
    linklist_t list;
    struct __actor **subscribers;
    actor_queue_flags_t flags;
    actor_queue_source_t src;
    priority_t priority;
} actor_queue_t;

typedef code_t(*actor_msg_handler_t)(struct __actor *actor, actor_queue_t *queue, actor_msg_t *msg);

typedef struct __actor {
    actor_queue_t *queue;
    actor_msg_handler_t msg_handler;
} actor_t;


// void init_actors(board_t *board); // TODO: rename

code_t actor_queue_add(actor_queue_source_t trigger_src, priority_t priority, actor_queue_t *out_queue);
code_t actor_queue_add_event(event_t *event_trigger, priority_t priority, actor_queue_t *out_queue);
code_t actor_queue_add_irq(irq_t *irq_trigger, priority_t priority, actor_queue_t *out_queue);


void actor_init(actor_t *actor, actor_msg_handler_t msg_handler);
code_t actor_subscribe(actor_t *actor, actor_queue_t *queue);

void actor_msg_deliver(actor_queue_t *queue, actor_msg_t *msg);
void actor_msg_return(actor_msg_t *msg);
actor_msg_t *actor_msg_compose();

#endif