#include "t3/sys/actors.h"
#include "t3/io/board.h"
#include "t3/io/irq.h"
#include "t3/containers/pool.h"
#include "t3/shared/hash.h"
#include "t3/log.h"


static slen_t __queue_count = 0;
static actor_queue_t __queues[BOARD_IRQ_COUNT];
static slen_t __actor_count = 0;
static actor_t *__actors = NULL;
static pool_t __msg_pool;
static actor_msg_t *__messages;
static hashtable_t __queue_src_map;

#define INIT_MSG_COUNT 24

static void *__queue_src_handler(event_t *event, void *sender, void *args) {
    actor_queue_t *queue = hashtable_get(&__queue_src_map, event);
    if (queue == NULL) {
        error(CODE_NULL_REF, "queue not found for event %p", event);
    }
    actor_msg_t *msg = actor_msg_compose();
    actor_msg_deliver(queue, msg);
    return NULL;
}

static void __queue_add_irq_src(actor_queue_t *queue, irq_t *irq, irq_flags_tr flag, irq_event_t *irq_event) {
    if (has_flags(irq->flags, flag)) {
        event_t *event = event_manager_add_event(&irq->events, irq_event);
        debug_set_namef(event, "irq[%i]event[%i]", irq->inst_num, *irq_event);
        hashtable_insert(&__queue_src_map, event, queue);
        event_manager_subscribe(&irq->events, irq_event, __queue_src_handler);
    }
}

static void __queue_init(actor_queue_t *queue, actor_queue_source_t trigger_src, priority_t priority) {
    linked_list_init(&queue->list, 8, true);
    queue->flags = ACTOR_QUEUE_FLAG_ACTIVE;
    queue->src = trigger_src;
    queue->priority = priority;
    
    if (queue->src.irq) {
        if (has_flags(queue->src.irq->flags, IRQ_FLAG_HARDWARE)) {
            __queue_add_irq_src(queue, queue->src.irq, IRQ_FLAG_RX, &IRQ_EVENT_RX);
            __queue_add_irq_src(queue, queue->src.irq, IRQ_FLAG_TX, &IRQ_EVENT_TX);
            __queue_add_irq_src(queue, queue->src.irq, IRQ_FLAG_EDGE_FALLING, &IRQ_EVENT_EDGE_FALLING);
            __queue_add_irq_src(queue, queue->src.irq, IRQ_FLAG_EDGE_RISING, &IRQ_EVENT_EDGE_RISING);
        }
    } else if (queue->src.event) {
        hashtable_insert(&__queue_src_map, queue->src.event, queue);
        event_subscribe(queue->src.event, __queue_src_handler);
    }
}

static void __actor_init(actor_t *actor, actor_queue_t *queue) {
    actor->queue = queue;
}

static void __actor_msg_init(actor_msg_t *msg) {
    msg->flags = 0;
}


void init_actors(board_t *board) {
    hashtable_config_t hash_config = {
        .key_type = HASHTABLE_KEY_PTR,
    };
    hashtable_init(&__queue_src_map, &hash_config);
    
    irq_mask_tr user_irq_mask = board_get_irq_user_mask(board);
    __queue_count = __actor_count = count_flags(user_irq_mask);
    // __queues = talloc(sizeof(actor_queue_t) * board->irq_cnt);
    __actors = talloc(sizeof(actor_t) * board->irq_cnt);

    actor_queue_t *queue = &__queues[0];
    actor_t *actor = __actors;
    container_size_tr i;
    
    for (i = 0; i < board->irq_cnt; i++) {
        // get all non-hw irq's to use as actor delivery queues
        irq_t *irq = board_get_irq(board, i);
        if (has_flags(user_irq_mask, i)) {
            __queue_init(queue, (actor_queue_source_t)irq, IRQ_PRIORITY_USER_DEF);
            set_flags(queue->flags, ACTOR_QUEUE_FLAG_HARDWARE, false);
        } else {
            // hw queues that actors subscribe to
            __queue_init(queue, (actor_queue_source_t)irq, IRQ_PRIORITY_HW_DEF);
            set_flags(queue->flags, ACTOR_QUEUE_FLAG_HARDWARE, true);
        }

        __actor_init(actor, queue);
        queue++;
        actor++;
    }

    // TODO: can we make collections smart enough to allocate/init item implementations
    // along-side the base item struct? this would allow us to avoid the need for a separate
    // list of objects to use as values for the list items.
    // maybe dynamically using runtime_info?
    __messages = talloc(ACTOR_MSG_SIZE * INIT_MSG_COUNT);
    pool_init(&__msg_pool, INIT_MSG_COUNT);
    for (i = 0; i < __msg_pool.base.count; i++) {
        actor_msg_t *msg = &__messages[i];
        __actor_msg_init(msg);
        __msg_pool.base.items[i].value = msg;
        msg->flags = 0;
    }
}

code_t actor_queue_add(actor_queue_source_t trigger_src, priority_t priority, slen_t actors) {
    if (!try_realloc((ptr_list_t)&__queues, sizeof(actor_queue_t) * (++__queue_count))) return CODE_ALLOC_FAIL;
    if (!try_realloc((ptr_list_t)&__actors, sizeof(actor_t) * (++__actor_count))) return CODE_ALLOC_FAIL;

    actor_queue_t *queue = &__queues[__queue_count - 1];
    actor_t *actor = &__actors[__actor_count - 1];

    __queue_init(queue, trigger_src, priority);
    __actor_init(actor, queue);

    return CODE_SUCCESS;
}

void actor_msg_deliver(actor_queue_t *queue, actor_msg_t *msg) {   
    linked_list_enqueue(&queue->list, msg, 0);
}

actor_msg_t *actor_msg_retrieve(actor_queue_t *queue) {
    if (queue->list.base.count > 0) {
        item_flags_tr flags;
        void *item = linked_list_dequeue(&queue->list, &flags);
        return (actor_msg_t *)item;
    }
    return NULL;
}

void actor_msg_return(actor_msg_t *msg) {
    pool_return(&__msg_pool, msg);
}

actor_msg_t *actor_msg_compose() {
    return pool_take(&__msg_pool);
}