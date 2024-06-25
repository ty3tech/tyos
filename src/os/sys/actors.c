#include "t3/sys/actors.h"
#include "t3/io/board.h"
#include "t3/io/irq.h"
#include "t3/containers/pool.h"
#include "t3/shared/hash.h"
#include "t3/log.h"


#define CFG_INIT_ACTOR_QUEUE_COUNT 8


static slen_t __queue_count = 0;
static actor_queue_t __queues[CFG_INIT_ACTOR_QUEUE_COUNT];
static slen_t __actor_count = 0;
static actor_t *__actors = NULL;
static pool_t __msg_pool;
static actor_msg_t *__messages;
static hashtable_t __queue_src_map;
static linked_list_t __failed_deliveries;

#define INIT_MSG_COUNT 24

typedef struct {
    actor_msg_t *msg;
    actor_queue_t *queue;
    code_t result;
    slen_t attempts;
} failed_msg_delivery_t;

static code_t __actor_msg_deliver(actor_queue_t *queue, actor_msg_t *msg);






//======== ACTOR_QUEUE ==========
static void __on_delivery_failure(actor_msg_t *msg, actor_queue_t *queue, code_t result) {
    failed_msg_delivery_t *delivery = talloc(sizeof(failed_msg_delivery_t));
    delivery->msg = msg;
    delivery->queue = queue;
    delivery->result = result;
    delivery->attempts = 1;
    linked_list_enqueue(&__failed_deliveries, delivery, 0);
}

static void __retry_failed_deliveries() {
    linked_item_t *item = __failed_deliveries.head;
    while (item != NULL) {
        failed_msg_delivery_t *delivery = item->base.value;
        code_t result = __actor_msg_deliver(delivery->queue, delivery->msg);
        if (result == CODE_SUCCESS) {
            linked_item_t *next = item->next;
            linked_list_remove_all(&__failed_deliveries, item);
            item = next;
        } else {
            delivery->attempts++;
            if (delivery->attempts > 3) {
                error(delivery->result, "failed to deliver message after %i attempts", delivery->attempts);
                linked_item_t *next = item->next;
                linked_list_remove_all(&__failed_deliveries, item);
                item = next;
            } else {
                item = item->next;
            }
        }
    }
}

static void *__hw_queue_src_handler(event_t *event, void *sender, void *args) {
    actor_queue_t *queue = hashtable_get(&__queue_src_map, event);
    if (queue == NULL) {
        error(CODE_NULL_REF, "queue not found for event %p", event);
    }
    irq_t *irq = args;
    hw_irq_msg_t *msg = (hw_irq_msg_t*)actor_msg_compose();
    msg->irq_type = irq->type;
    msg->hw = sender;
    code_t result = __actor_msg_deliver(queue, &msg->base);

    if (result != CODE_SUCCESS) {
        __on_delivery_failure(&msg->base, queue, result);
    }
    
    return NULL;
}

static void *__usr_queue_src_handler(event_t *event, void *sender, void *args) {
    actor_queue_t *queue = hashtable_get(&__queue_src_map, event);
    if (queue == NULL) {
        error(CODE_NULL_REF, "queue not found for event %p", event);
    }
    // TODO:
    
    return NULL;
}

static void __hw_queue_add_irq_src(actor_queue_t *queue, irq_t *irq, irq_flags_tr flag, irq_event_t *irq_event) {
    if (has_flags(irq->flags, flag)) {
        event_t *event = event_manager_add_event(&irq->events, irq_event);
        debug_set_namef(event, "irq[%i]event[%i]", irq->inst_num, *irq_event);
        hashtable_insert(&__queue_src_map, event, queue);
        event_manager_subscribe(&irq->events, irq_event, __hw_queue_src_handler);
    }
}

static void __queue_init(actor_queue_t *queue, actor_queue_source_t trigger_src, priority_t priority) {
    linked_list_init(&queue->list, 8, true);
    queue->flags = ACTOR_QUEUE_FLAG_ACTIVE;
    queue->src = trigger_src;
    queue->priority = priority;
    
    if (has_flags(queue->flags, ACTOR_QUEUE_FLAG_HARDWARE)) {
        // hw and user both have triggered event
        __hw_queue_add_irq_src(queue, queue->src.irq, IRQ_FLAG_RX, &IRQ_EVENT_TRIGGERED);
        if (has_flags(queue->src.irq->flags, IRQ_FLAG_HARDWARE)) {
            // hw-only events
            __hw_queue_add_irq_src(queue, queue->src.irq, IRQ_FLAG_RX, &IRQ_EVENT_RX);
            __hw_queue_add_irq_src(queue, queue->src.irq, IRQ_FLAG_TX, &IRQ_EVENT_TX);
            __hw_queue_add_irq_src(queue, queue->src.irq, IRQ_FLAG_EDGE_FALLING, &IRQ_EVENT_EDGE_FALLING);
            __hw_queue_add_irq_src(queue, queue->src.irq, IRQ_FLAG_EDGE_RISING, &IRQ_EVENT_EDGE_RISING);
        }
    } else {
        if (queue->src.event) {
            hashtable_insert(&__queue_src_map, queue->src.event, queue);
            event_subscribe(queue->src.event, __usr_queue_src_handler);
        }
    }
}

code_t actor_queue_add_event(event_t *trigger_src, priority_t priority, actor_queue_t *out_queue) {
    validate(trigger_src != NULL);
    validate(__queue_count < CFG_INIT_ACTOR_QUEUE_COUNT);
    
    actor_queue_t *queue = &__queues[__queue_count++];
    set_flags(queue->flags, ACTOR_QUEUE_FLAG_HARDWARE, false);

    board_get_irq_user_mask(sys.board);
    
}

code_t actor_queue_add_irq(irq_t *trigger_src, priority_t priority, actor_queue_t *out_queue) {
    validate(trigger_src != NULL);
    validate(__queue_count < CFG_INIT_ACTOR_QUEUE_COUNT);

    actor_queue_t *queue = &__queues[__queue_count++];
    set_flags(queue->flags, ACTOR_QUEUE_FLAG_HARDWARE, true);
    trigger_src->priority = priority;
    __queue_init(queue, (actor_queue_source_t)trigger_src, priority);
    out_queue = queue;

   
        // if (!try_realloc((ptr_list_t)&__queues, sizeof(actor_queue_t) * (++__queue_count))) return CODE_ALLOC_FAIL;
        // if (!try_realloc((ptr_list_t)&__actors, sizeof(actor_t) * (++__actor_count))) return CODE_ALLOC_FAIL;

        // actor_queue_t *queue = &__queues[__queue_count - 1];
        // // actor_t *actor = &__actors[__actor_count - 1];

        // __queue_init(queue, trigger_src, priority);
        // // __actor_init(actor, queue);
        // out_queue = queue;

    return CODE_SUCCESS;
}




//======== ACTOR ================
void actor_init(actor_t *actor, actor_msg_handler_t msg_handler) {
    actor->queue = NULL;
    actor->msg_handler = msg_handler;
}

static code_t __actor_handle_message(actor_t *actor, actor_queue_t *queue, actor_msg_t *msg) {
    if (actor->msg_handler != NULL) {
        return actor->msg_handler(actor, queue, msg);
    } else {
        return error(CODE_NULL_REF, "actor %p has no message handler", actor);
    }
}

code_t actor_subscribe(actor_t *actor, actor_queue_t *queue) {
    if (queue->list.head == NULL || has_flags(queue->list.head->base.flags, LIST_ITEM_FLAG_ACTOR)) {
        actor->queue = queue;
        return linked_list_enqueue(&queue->list, actor, LIST_ITEM_FLAG_ACTOR);
    } else {
        if (actor->msg_handler != NULL) {
            item_flags_tr flags;
            actor_msg_t *msg = linked_list_dequeue(&queue->list, &flags);
            code_t result = __actor_handle_message(actor, queue, msg);

            if (result != CODE_SUCCESS) {
                // return the message to the front queue if the handler failed
                __on_delivery_failure(msg, queue, result);
            }

            return result;
        } else {
            return error(CODE_NULL_REF, "actor %p has no message handler", actor);
        }
    }
}

code_t actor_send_msg(actor_t *actor, actor_queue_t *queue, actor_msg_t *msg) {
    validate(actor != NULL);
    validate(msg != NULL);

    if (queue == NULL) {
        queue = actor->queue;
    }

    validate(queue != NULL);


    // TODO: outbound for hw queue
    // return __actor_msg_deliver(actor->queue, msg);
}





//======== ACTOR_MESSAGE ========
static void __actor_msg_init(actor_msg_t *msg) {
    msg->flags = 0;
}

static code_t __actor_msg_deliver(actor_queue_t *queue, actor_msg_t *msg) {   
    if (queue->list.head != NULL && has_flags(queue->list.head->base.flags, LIST_ITEM_FLAG_ACTOR)) {
        // there is a subscriber waiting in the queue for a message, deliver immediately
        actor_t *actor = (actor_t *)linked_list_dequeue(&queue->list, NULL);
        return __actor_handle_message(actor, queue, msg);
    } else {
        return linked_list_enqueue(&queue->list, msg, 0);
    }
}

void actor_msg_return(actor_msg_t *msg) {
    pool_return(&__msg_pool, msg);
}

actor_msg_t *actor_msg_compose() {
    return pool_take(&__msg_pool);
}





//======== INITIALIZATION ==================
__attribute__((constructor))
static void __init_actors() {
#if CFG_USR_ACTORS_ENABLED
    debug("initializing actors");
    
    hashtable_config_t hash_config = {
        .key_type = HASHTABLE_KEY_PTR,
    };
    hashtable_init(&__queue_src_map, &hash_config);
    linked_list_init(&__failed_deliveries, 2, true);
    
    // irq_mask_tr user_irq_mask = board_get_irq_user_mask(board);
    // __queue_count = __actor_count = count_flags(user_irq_mask);
    // // __queues = talloc(sizeof(actor_queue_t) * board->irq_cnt);
    // // __actors = talloc(sizeof(actor_t) * board->irq_cnt);

    // actor_queue_t *queue = &__queues[0];
    // // actor_t *actor = __actors;
    container_size_tr i;
    
    // for (i = 0; i < board->irq_cnt; i++) {
    //     // get all non-hw irq's to use as actor delivery queues
    //     irq_t *irq = board_get_irq(board, i);
    //     __queue_init(queue, (actor_queue_source_t)irq, irq->priority);
    //     set_flags(queue->flags, ACTOR_QUEUE_FLAG_HARDWARE, !has_flags(user_irq_mask, i));

    //     // __actor_init(actor, queue);
    //     queue++;
    //     // actor++;
    // }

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
#endif
}