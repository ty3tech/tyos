#include "t3/sys/os.h"
#include "t3/sys/actors.h"
#include "t3/io/board.h"
#include "t3/io/irq.h"
#include "t3/containers/pool.h"


static slen_t __queue_count = 0;
static actor_queue_t *__queues = NULL;
static slen_t __actor_count = 0;
static actor_t *__actors = NULL;
static pool_t __msg_pool;


static void __queue_init(actor_queue_t *queue, irq_t *irq, priority_t priority) {
    linked_list_init(&queue->list, 8, true);
    queue->flags = ACTOR_QUEUE_FLAG_ACTIVE;
    queue->irq = irq;
    queue->priority = priority;
}

static void __actor_init(actor_t *actor, actor_queue_t *queue) {
    actor->queue = queue;
}



void init_actors() {
    irq_mask_tr mask = board_get_irq_user_mask(sys.board);
    __queue_count = __actor_count = flag_count(mask);
    __queues = talloc(sizeof(actor_queue_t) * __queue_count);
    __actors = talloc(sizeof(actor_t) * __actor_count);

    actor_queue_t *queue = __queues;
    actor_t *actor = __actors;

    for (unsigned char i = 0; i < sys.board->irq_cnt; i++) {
        if (has_flag(mask, i)) {
            irq_t *irq = board_get_irq(sys.board, i);

            __queue_init(queue, irq, PRIORITY_MIN);
            __actor_init(actor, queue);

            queue++;
            actor++;
        }
    }

    pool_init(&__msg_pool, ACTOR_MSG_SIZE);
}

code_t actor_queue_add(irq_t *irq, priority_t priority, slen_t actors) {
    if (!try_realloc((ptr_list_t)&__queues, sizeof(actor_queue_t) * (++__queue_count))) return CODE_ALLOC_FAIL;
    if (!try_realloc((ptr_list_t)&__actors, sizeof(actor_t) * (++__actor_count))) return CODE_ALLOC_FAIL;

    actor_queue_t *queue = &__queues[__queue_count - 1];
    actor_t *actor = &__actors[__actor_count - 1];

    __queue_init(queue, irq, priority);
    __actor_init(actor, queue);

    return CODE_SUCCESS;
}

void actor_queue_deliver_msg(actor_queue_t *queue, actor_msg_t *msg) {   
    linked_list_enqueue(&queue->list, msg, 0);
}

void actor_queue_retrieve_msg(actor_queue_t *queue) {
    if (queue->list.base.count > 0) {
        item_flags_tr flags;
        void *item = linked_list_dequeue(&queue->list, &flags);
    }
}