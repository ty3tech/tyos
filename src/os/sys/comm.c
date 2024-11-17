#include "t3/core/log.h"
#include "t3/serialization.h"
#include "t3/sys/comm.h"
#include "t3/io/irq.h"
#include "t3/sys/os.h"
#include <assert.h>
#include "t3/core/containers/hashtable.h"
#include "t3/sys/messages.h"
#include "t3/core/time.h"
#include <string.h>


#if OS_CAPS(SYS_COMM)


#define MSG_BUF_SIZE 256
static byte_t __serializer_buf[MSG_BUF_SIZE];
static bytes_t __serializer_data = {
    .allocd = false,
    .size = MSG_BUF_SIZE,
    .buf = __serializer_buf
};
#define MSG_WRAPPER_DATATYPE DATATYPE_UINT32
const static id32_t __magic_header = 0x97b3e6f2;
const static id32_t __magic_footer = 0x3b94d5a7;
#define MSG_WRAPPER_SIZE (sizeof(__magic_header) + sizeof(__magic_footer))
#define MSG_START_OFFSET 0

static int __syscomm_msg_id_cmp(void *a, void *b);
int (*syscomm_msg_type_comparer)(void *a, void *b) = &__syscomm_msg_id_cmp;

typedef struct __syscomm_msg_queue {
    syscomm_msg_t *msg;
    bool is_sent;
    struct __syscomm_msg_queue *next;
} syscomm_msg_queue_t;

static hashtable_t __syscomm_msg_reg = {0};
// static hashtable_t __syscomm_msg_handlers = {0};
// static hashtable_t __sent_msgs = {0};
static syscomm_msg_t __receive_head = {0};
static syscomm_msg_ack_t __ack = {0};
static serializer_t __msg_serializer = {0};
static idgen_t __idgen = {0};
// static syscomm_msg_id_t __last_rx_id = 0;
#if CFG_SYS_SYSCOMM_REQUIRE_ACKS
static syscomm_msg_id_t __last_ack_id = 0;
#endif
static syscomm_msg_queue_t *__tx_queue = NULL;
static syscomm_msg_queue_t *__rx_queue = NULL;
static runtime_obj_t __rx_runtime_obj = {0};

static serialized_field_t __msg_header_field = { .name = "__head__", .type = MSG_WRAPPER_DATATYPE, .size = sizeof(__magic_header), .len = 1, .pvalue = (void*)&__magic_header };
static serialized_field_t __msg_footer_field = { .name = "__foot__", .type = MSG_WRAPPER_DATATYPE, .size = sizeof(__magic_footer), .len = 1, .pvalue = (void*)&__magic_footer };
static serialized_fields_t __syscomm_msg_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "src_sys_id", .type = DATATYPE_UINT32, .size = sizeof(system_id_t), .len = 1, .pvalue = NULL },
        { .name = "dst_sys_id", .type = DATATYPE_UINT32, .size = sizeof(system_id_t), .len = 1, .pvalue = NULL },
        { .name = "id", .type = DATATYPE_UINT32, .size = sizeof(syscomm_msg_id_t), .len = 1, .pvalue = NULL },
        { .name = "type", .type = DATATYPE_UINT32, .size = sizeof(syscomm_msg_type_t), .len = 1, .pvalue = NULL },
        { .name = "timestamp", .type = DATATYPE_UINT32, .size = sizeof(ticks_t), .len = 1, .pvalue = NULL },
        { .name = "is_response", .type = DATATYPE_BOOL, .size = sizeof(bool), .len = 1, .pvalue = NULL },
    },
    .count = 6,
};

static inline serialized_fields_t *__syscomm_msg_get_fields(void *impl) {
    syscomm_msg_t *msg = impl;
    __syscomm_msg_fields.fields[0].pvalue = &msg->src_sys_id;
    __syscomm_msg_fields.fields[1].pvalue = &msg->dst_sys_id;
    __syscomm_msg_fields.fields[2].pvalue = &msg->id;
    __syscomm_msg_fields.fields[3].pvalue = &msg->type;
    __syscomm_msg_fields.fields[4].pvalue = &msg->timestamp;
    __syscomm_msg_fields.fields[5].pvalue = &msg->is_response;
    return &__syscomm_msg_fields;
}

static void *__syscomm_msg_clone(void *obj, bool deep) {
    syscomm_msg_t *msg = obj;
    syscomm_msg_t *clone = (syscomm_msg_t*)mem->alloc(sizeof(syscomm_msg_t));
    *clone = *msg;
    clone->was_allocated = true;

    return clone;
}

static void __syscomm_msg_reset(void *impl) {
    syscomm_msg_t *msg = (syscomm_msg_t*)impl;
    msg->src_sys_id = 0;
    msg->dst_sys_id = 0;
    msg->id = 0;
    msg->type = SYSCOMM_MSG_NONE;
    msg->timestamp = 0;
    msg->is_response = false;
    msg->was_allocated = false;
}

static void __syscomm_msg_dispose(void *impl) {
    syscomm_msg_t *msg = impl;
    if (!msg->was_allocated) {
        warn("attempted to dispose non-allocated syscomm message id=%i");
        return;
    }
    syscomm_msg_def_t *def = syscomm_msg_get_def(msg->type);
    if (def == NULL) {
        warn("msg has unregistered type code: %i", msg->type); \
        if (!__msg_serializer.is_async) {
            // in async mode, base msg is stored in serializer buffer so we cant free it...
            mem->free(msg);
        }
    } else {
        debug("disposing syscomm message, id=%i, type=%i", msg->id, msg->type);
        def->runtime->disposable.dispose(msg);
        mem->free(msg);

        // if (!__msg_serializer.is_async) {
            // in async mode, base msg is stored in serializer buffer so we cant free it...
            // runtime_obj_t obj;
            // runtime_obj_init(&obj, def->runtime, msg, false);
            // mem->free(msg, runtime_obj_size(&obj));
        // }
    }
    msg->was_allocated = false;
}

runtime_info_t syscomm_msg_runtime = {
    .type_size = sizeof(syscomm_msg_t),
    .reset = &__syscomm_msg_reset,
    .clone = &__syscomm_msg_clone,
    .disposable = {
        .dispose = &__syscomm_msg_dispose,
    },
    .serializable = {
        .get_fields = &__syscomm_msg_get_fields,
        .on_deserialized = NULL
    }
};

static void __enqueue_msg(syscomm_msg_queue_t **queue, syscomm_msg_t *msg) {
    if (queue == NULL || *queue == NULL) {
        syscomm_msg_queue_t *current = (syscomm_msg_queue_t*)mem->alloc(sizeof(syscomm_msg_queue_t));
        *queue = current;
        current->msg = msg;
        current->is_sent = false;
        current->next = NULL;
    } else {
        syscomm_msg_queue_t *current = *queue;
        while (current->next != NULL) {
            current = current->next;
        }
        if (current->msg == NULL) {
            current->msg = msg;
            current->is_sent = false;
        } else {
            current->next = (syscomm_msg_queue_t*)mem->alloc(sizeof(syscomm_msg_queue_t));
            current->next->msg = msg;
            current->next->next = NULL;
            current->next->is_sent = false;
        }
    }
}

static syscomm_msg_t *__dequeue_msg(syscomm_msg_queue_t **queue) {
    if (queue == NULL || *queue == NULL) {
        return NULL;
    } else {
        syscomm_msg_queue_t *current = *queue;
        syscomm_msg_t *msg = current->msg;
        *queue = current->next;
        current->msg = NULL;
        current->next = NULL;
        mem->free(current);

        return msg;
    }
}

static syscomm_msg_t *__dequeue_msg_by_id(syscomm_msg_queue_t *queue, syscomm_msg_id_t msg_id) {
    if (queue == NULL) {
        return NULL;
    } else {
        syscomm_msg_queue_t *current = queue;
        syscomm_msg_queue_t *prev = NULL;
        while (current != NULL) {
            if (current->msg->id == msg_id) {
                syscomm_msg_t *msg = current->msg;
                if (prev != NULL) {
                    // if the msg is further in the queue for some reason, remove and repair the queue
                    prev->next = current->next;
                } else {
                    // the removed msg should normally be the head of the queue
                    __tx_queue = current->next;
                }
                current->msg = NULL;
                current->next = NULL;
                mem->free(current);
                return msg;
            } else {
                prev = current;
                current = current->next;
            }
        }
        error(CODE_KEY_NOT_FOUND, "failed to find msg id=%i in tx queue", msg_id);
        return NULL;
    }
}

#define REG(type) \
    syscomm_msg_def_t *reg = syscomm_msg_get_def(type); \
    if (reg == NULL) { \
        error(CODE_INVALID_DATA, "msg has unknown type code: %i", type); \
        return CODE_INVALID_DATA; \
    }
    // assert(reg != NULL)



static int __syscomm_msg_id_cmp(void *a, void *b) {
    id32_t typeval_a = (id32_t)*(syscomm_msg_type_t*)a;
    id32_t typeval_b = (id32_t)*(syscomm_msg_type_t*)b;

    return typeval_a - typeval_b;

    // return *(syscomm_msg_id_t*)a - *(syscomm_msg_id_t*)b;
}

static bool __validate(code_t code) {
    if (code != CODE_SUCCESS) {
        error(code, "syscomm error, code=%i", code);
        return false;
    } else {
        return true;
    }
}

static void __syscomm_msg_reg_init() {
    if (hashtable_is_initialized(&__syscomm_msg_reg)) {
        return;
    }

    // we will need the serializer initialized to calculate msg sizes
    // TODO: define total msg type count somewhere
    hashtable_config_t config = hashtable_config_default();
    debug_name_set(&config, "syscomm_reg");
    config.key_type = HASHTABLE_KEY_INT;
    config.key_size = sizeof(id32_t);
    config.size_hint = 16;
    hashtable_init(&__syscomm_msg_reg, &config);
    debug("syscomm msg registry initialized");
}
STARTUP_TASK(__syscomm_msg_reg_init, 10, NULL)


static len_t __calc_msg_size(syscomm_msg_def_t *def, syscomm_msg_t *msg) {
    len_t size = MSG_WRAPPER_SIZE + serialized_fields_size(&__syscomm_msg_fields);

    size += serialized_fields_size(def->runtime->serializable.get_fields(msg));

    debug("calculated msg type=%i, size=%i", *def->msg_type, size);
    return size;
}

const char *syscomm_msg_name(syscomm_msg_type_t type) {
    syscomm_msg_def_t *def = syscomm_msg_get_def(type);
    if (def == NULL) {
        return "(unknown)";
    } else {
        return def->name;
    }
}


static code_t __async_read_field(serializer_t *serializer, serialized_field_t *field) {
    if (field->name == __msg_header_field.name) {
        id32_t header = (id32_t)*(unsigned int*)field->pvalue;
        debug("verifying magic header %x == %x", header, __magic_header);
        if (header != __magic_header) {
            return error(CODE_INVALID_DATA, "syscomm message missing or invalid magic header: %x != %x", header, __magic_header);
        }
    } else if (strcmp(field->name, "type") == 0) {
        syscomm_msg_type_t type = *(syscomm_msg_type_t*)field->pvalue;
        syscomm_msg_def_t *reg = syscomm_msg_get_def(type);
        if (reg == NULL) {
            return error(CODE_INVALID_DATA, "msg has unregistered type code: %i", type);
        } else {
            debug("rx msg_type[%i]: (%s)", type, reg->name);
        }

        syscomm_msg_t *msg = serializer_get_obj(serializer, MSG_START_OFFSET);
        if (reg->runtime->reset != NULL) {
            reg->runtime->reset(msg);
        }

        runtime_obj_init(&__rx_runtime_obj, reg->runtime, msg, false);
        __msg_serializer.rx_job.runtime_obj = &__rx_runtime_obj;

        // TODO: do we need to reset the msg here? we just did it above...
        if (reg->runtime->reset != NULL) {
            reg->runtime->reset(msg);
        }

        serialized_fields_t *impl_fields = reg->runtime->serializable.get_fields(msg);
        if (!__validate(serializer_read_fields(serializer, impl_fields))) {
            return CODE_ERROR;
        }

        if (!__validate(serializer_read_field(serializer, &__msg_footer_field))) {
            return CODE_ERROR;
        }
    } else if (field->name == __msg_footer_field.name) {
        id32_t footer = (id32_t)*(unsigned int*)field->pvalue;
        if (footer != __magic_footer) {
            return error(CODE_INVALID_DATA, "syscomm message missing or invalid magic footer: %x != %x", footer, __magic_footer);
        } else {
            // TODO: trigger end of msg read
            serializer_finish_job(serializer, &serializer->rx_job);
        }
    }
    return CODE_SUCCESS;
}

static void *__on_async_read_field(event_t *event, void *sender, void *args, void *state) {
    serializer_t *serializer = (serializer_t*)sender;
    serialized_field_t *field = (serialized_field_t*)args;

    code_t result = __async_read_field(serializer, field);

    if (result != CODE_SUCCESS) {
        // cancel serializer rx_job?
        serializer_cancel_job(serializer, &__msg_serializer.rx_job);
    }
    return NULL;
}

static code_t __syscomm_msg_deserialize_async(serializer_t *serializer) {
    if (serializer->state == SERIALIZER_STATE_IDLE) {
        debug("beginning async syscomm msg read");
        
        syscomm_msg_t *msg = serializer_get_obj(serializer, MSG_START_OFFSET);

        __syscomm_msg_reset(msg);

        if (!__validate(serializer_begin_read(serializer)) ||
            !__validate(serializer_read_field(serializer, &__msg_header_field)) ||
            !__validate(serializer_read_fields(serializer, __syscomm_msg_get_fields(msg)))) {
            return CODE_ERROR;
        }
    }
    
    return serializer_continue_read(serializer);
}

static void *__on_syscomm_irq_rx(event_t *event, void *sender, void *args) {
    // irq_disable(sys.comm.recv->irq_rx);
    __syscomm_msg_deserialize_async(&__msg_serializer);
    // syscomm_receive(&sys.comm);
    // irq_enable(sys.comm.recv->irq_rx);
    return NULL;
}

static void *__on_serializer_job_finished(event_t *event, void *sender, void *args, void *state) {
    serializer_t *serializer = (serializer_t*)sender;
    syscomm_msg_t *rcv_msg = args; //serializer_get_obj(&__msg_serializer, MSG_START_OFFSET);
    syscomm_msg_def_t *def = syscomm_msg_get_def(rcv_msg->type);
    if (def == NULL) {
        error(CODE_INVALID_DATA, "msg has unregistered type code: %i", rcv_msg->type); \
        return NULL;
    }

    syscomm_msg_t *msg;
    if (def->runtime->clone != NULL) {
        msg = def->runtime->clone(rcv_msg, true);
    } else {
        error(CODE_UNIMPLEMENTED, "syscomm_msg type=%i did not provide clone function", rcv_msg->type);
        return NULL;
        // len_t size = def->runtime->calc_size(rcv_msg);
        // syscomm_msg_t *msg = mem->alloc(size);
        // memcpy(msg, args, size);
    }
    msg->was_allocated = true;

    if (def->runtime->serializable.on_deserialized != NULL) {
        def->runtime->serializable.on_deserialized(msg);
    }

    __enqueue_msg(&__rx_queue, msg);
    
    // TODO: handle non-async serializer mode differently?
    debug("serializer rx_job finished, job_id=%i, msg_id=%i, msg_type=%s", serializer->rx_job.id, msg->id, syscomm_msg_name(msg->type));
    // syscomm_msg_received(&sys.comm, msg);
    serializer_reset_job(&__msg_serializer, &__msg_serializer.rx_job);
    return NULL;
}

void syscomm_init(syscomm_t *comm) {
    debug("syscomm_init");
    comm->use_irq_receive = false;
    comm->send = NULL;
    comm->recv = NULL;
    syscomm_msg_init(&__ack.base, SYSCOMM_MSG_ACK);
    __ack.ack_msg_id = 0;
    event_init(&comm->on_msg_receive);
    event_manager_init(&comm->rx_events, HASHTABLE_KEY_INT);

    len_t len = hashtable_get_count(&__syscomm_msg_reg);
    void **keys = hashtable_get_keys(&__syscomm_msg_reg);
    for (len_t i = 0; i < len; i++) {
        syscomm_msg_def_t *def = hashtable_get(&__syscomm_msg_reg, keys[i]);
        debug("syscomm msg def: type=%i, name=%s", *def->msg_type, def->name);
    }
    mem->free(keys);
}

static void *__on_syscomm_stream_rx(event_t *event, void *sender, void *args, void *state) {
    stream_t *stream = sender;
    syscomm_t *comm = stream->impl;
    // TODO: event based message handling
    return NULL;
}

static void *__on_syscomm_stream_tx(event_t *event, void *sender, void *args, void *state) {
    stream_t *stream = sender;
    syscomm_t *comm = stream->impl;
    // TODO: event based message handling
    return NULL;
}

static void *__on_syscomm_stream_error(event_t *event, void *sender, void *args, void *state) {
    stream_t *stream = sender;
    syscomm_t *comm = stream->impl;
    return NULL;
}

code_t syscomm_add_module(syscomm_t *comm, module_t *module, stream_t *send, stream_t *recv) {
    debug("syscomm adding module id=%x with stream tx=%x, rx=%x", module->id, send, recv);
    // TODO: verify streams
    // TODO: multi-module support?

    comm->send = send;
    comm->recv = recv;

    if (comm->send == NULL && comm->recv == NULL) {
        warn("module does not support syscomm");
        return CODE_SUCCESS;
    } else if (comm->send == NULL) {
        warn("module does not support syscomm send");
    } else if (comm->recv == NULL) {
        warn("module does not support syscomm receive");
    }
    
    serializer_init(&__msg_serializer, &__serializer_data, sys.comm.recv, sys.comm.send);

    // TODO: sort out these options (non-async, IRQ, etc.)
    
    // if (comm->use_irq_receive && comm->recv->irq_rx != NULL) {
    //     comm->use_irq_receive = try(irq_enable(sys.comm.recv->irq_rx));
        
    //     if (comm->use_irq_receive && try(event_subscribe(&comm->recv->irq_rx->on_trigger, __on_syscomm_irq_rx))) {
    //         debug("syscomm irq enabled");
    //         __msg_serializer.is_async = true;
    //         event_subscribe(&__msg_serializer.on_async_read_field, __on_async_read_field);
    //     } else {
    //         comm->use_irq_receive = false;
    //         __msg_serializer.is_async = false;
    //         debug("syscomm irq disabled");
    //     }
    // } else {
    //     comm->use_irq_receive = false;
    //     __msg_serializer.is_async = false;
    // }

    __msg_serializer.is_async = true;

    if (comm->recv != NULL) {
        if (comm->use_irq_receive) {
            event_manager_subscribe(&comm->recv->events, &STREAM_EVENT_RX, __on_syscomm_stream_rx, comm);
        } else {
            event_subscribe(&__msg_serializer.on_async_read_field, &__on_async_read_field, NULL);
            event_subscribe(&__msg_serializer.on_job_finished, &__on_serializer_job_finished, NULL);
        }

        event_manager_subscribe(&comm->recv->events, &STREAM_EVENT_ERROR, __on_syscomm_stream_error, comm);
    }
    if (comm->send != NULL) {
        if (comm->use_irq_receive) {
            event_manager_subscribe(&comm->send->events, &STREAM_EVENT_TX, __on_syscomm_stream_tx, comm);
        } else {

        }

        event_manager_subscribe(&comm->send->events, &STREAM_EVENT_ERROR, __on_syscomm_stream_error, comm);
    }

    return CODE_SUCCESS;
}

void syscomm_msg_init(syscomm_msg_t *msg, syscomm_msg_type_t type) {
    __syscomm_msg_reset(msg);
    msg->src_sys_id = sys.id;
    msg->type = type;
    msg->timestamp = sys.clk.ticks;
}

code_t syscomm_msg_register_def(syscomm_msg_def_t *def) {
    __syscomm_msg_reg_init();

    if (def->msg_type == &SYSCOMM_MSG_TEMPLATE) {
        // if template message ends up in build, don't register it
        return CODE_SUCCESS;
    } else if (def->msg_type == SYSCOMM_MSG_NONE) {
        return error(CODE_INVALID_PARAM, "invalid syscomm_msg type=%i", def->msg_type);
    }

    if (def->runtime->serializable.get_fields == NULL) {
        return error(CODE_INVALID_PARAM, "syscomm_msg type=%i did not provide serialization functions", def->msg_type);
    }
    
    id32_t typeval = *def->msg_type;

    if (hashtable_insert(&__syscomm_msg_reg, (void *)def->msg_type, def) == 0) {
        debug("syscomm_msg registered, type=%i, size=%i", def->msg_type, def->runtime->type_size);
        return CODE_SUCCESS;
    } else {
        warn("failed to register syscomm message type %i", def->msg_type);
        return CODE_ERROR;
    }
}

syscomm_msg_def_t *syscomm_msg_get_def(syscomm_msg_type_t type) {
    return hashtable_get(&__syscomm_msg_reg, &type);
}

static code_t __syscomm_msg_serialize(syscomm_msg_t *msg, serializer_t *serializer) {
    syscomm_msg_def_t *reg = syscomm_msg_get_def(msg->type);
    if (reg == NULL) {
        return error(CODE_INVALID_DATA, "msg has unregistered type code: %i", msg->type); \
    }

    serializer_begin_write(serializer, __calc_msg_size(reg, msg));
    // serializer_write(serializer, "__head__", DATATYPE_UINT32, &__magic_header, sizeof(__magic_header), 1);
    serializer_write_field(serializer, &__msg_header_field);
    serializer_write_fields(serializer, __syscomm_msg_get_fields(msg));

    serialized_fields_t *fields = reg->runtime->serializable.get_fields(msg);
    serializer_write_fields(serializer, fields);
    
    serializer_write_field(serializer, &__msg_footer_field);
    // serializer_write(serializer, "__end__", DATATYPE_UINT32, &__magic_footer, sizeof(__magic_footer), 1);

    return serializer_end_write(serializer);

    // debug("serialized syscomm message, size %i: %s", result->size, result->buf);


    // return result;
}

static syscomm_msg_t *__syscomm_msg_deserialize(serializer_t *serializer) {
    syscomm_msg_t *msg = &__receive_head; //(syscomm_msg_t*)malloc(data->size);
    id32_t header;

    if (!__validate(serializer_begin_read(serializer)) ||
        !__validate(serializer_read(serializer, "__head__", MSG_WRAPPER_DATATYPE, &header, sizeof(__magic_header))) ||
        !__validate(serializer_read_fields(serializer, __syscomm_msg_get_fields(msg)))) {
            return NULL;
    }

    if (header != __magic_header) {
        error(CODE_INVALID_DATA, "syscomm message missing magic header: %i", header);
        return NULL;
    }

    syscomm_msg_def_t *reg = syscomm_msg_get_def(msg->type);
    if (reg == NULL) {
        error(CODE_INVALID_DATA, "msg has unregistered type code: %i", msg->type); \
        return NULL;
    }
    
    serialized_fields_t *impl_fields = NULL;
    impl_fields = reg->runtime->serializable.get_fields(msg);
    if (!__validate(serializer_read_fields(serializer, impl_fields))) {
        return NULL;
    }

    id32_t footer;

    if (!__validate(serializer_read(serializer, "__end__", MSG_WRAPPER_DATATYPE, &footer, sizeof(__magic_footer))) || 
        !__validate(serializer_end_read(serializer))) {
        return NULL;
    }

    if (footer != __magic_footer) {
        error(CODE_INVALID_DATA, "syscomm message missing magic footer: %i", footer);
        return NULL;
    }

    return msg;
}

static code_t __syscomm_send(syscomm_t *comm, syscomm_msg_t *msg) {
    if (comm->send == NULL) {
        // skip if module does not support syscomm
        warn("syscomm_send called but send stream was never provided.");
        return CODE_SUCCESS;
    }

    indent(1);
    debug("serializing syscomm_msg type=%s, is_rsp=%i, ", syscomm_msg_name(msg->type), msg->is_response);
    
    msg->src_sys_id = sys.id;
    msg->timestamp = sys.clk.ticks;

    code_t result = __syscomm_msg_serialize(msg, &__msg_serializer);

    if (result == CODE_SUCCESS) {
        debug("successfully sent syscomm message, id=%x, type=%s", msg->id, syscomm_msg_name(msg->type));
    } else {
        result = error(CODE_ERROR, "failed to serialize syscomm message");
    }

    // TODO: keep message in queue until ack received?
    if (msg->was_allocated) {
        __syscomm_msg_dispose(msg);
    }

    // TODO: msg_sent event for async sends
    if (!__msg_serializer.auto_reset_jobs) {
        serializer_reset_job(&__msg_serializer, &__msg_serializer.tx_job);
    }

    indent(-1);
    return result;
}

static code_t __syscomm_receive(syscomm_t *comm) {
    debug("receiving syscomm_msg...");
    syscomm_msg_t *msg = __syscomm_msg_deserialize(&__msg_serializer);

    if (msg == NULL) {
        error(CODE_ERROR, "failed to deserialize syscomm msg");
        return CODE_ERROR;
    }

    syscomm_msg_def_t *reg = syscomm_msg_get_def(msg->type);
    if (reg == NULL) {
        error(CODE_INVALID_DATA, "msg has unregistered type code: %i", msg->type); \
        return CODE_INVALID_DATA;
    }

    code_t result = syscomm_msg_received(comm, msg);

    if (msg->was_allocated) {
        __syscomm_msg_dispose(msg);
    }
    
    return result;
}

static void __update_send_async(syscomm_t *comm) {
    // TODO: send a max of 1 msg per frame?
    if (__tx_queue != NULL) {
        if (__tx_queue->is_sent) {
            // waiting for ack of previous message
            time_base_t elapsed = time_elapsed(__tx_queue->msg->timestamp, sys.clk.ticks, TIME_PREC_TICKS, TIME_PREC_MS);
            if (elapsed > 1000) {
                // TODO: clear out any pending data from uart/rbuf?
                // TODO: send a rx_failure msg requesting a re-send?
                warn("TX: message %i timed out after %i ms", __tx_queue->msg->id, elapsed);
                __tx_queue->is_sent = false;
            } else {
                // debug("TX: waited %0.2lfms for ack of msg %i", elapsed, __tx_queue->msg->id);
            }
        } else {
            __tx_queue->is_sent = true;
            if (__syscomm_send(comm, __tx_queue->msg) != CODE_SUCCESS) {
                __tx_queue->is_sent = false;
            }
        }
    }
}

code_t syscomm_req(syscomm_t *comm, syscomm_msg_t *msg) {
    msg->id = idgen_next(&__idgen);
    msg->is_response = false;
    // __enqueue_msg(msg);
    return __syscomm_send(comm, msg);
}

code_t syscomm_rsp(syscomm_t *comm, syscomm_msg_t *msg) {
    msg->is_response = true;
    msg->dst_sys_id = msg->src_sys_id;
    // __enqueue_msg(msg);
    return __syscomm_send(comm, msg);
}

code_t syscomm_rsp_error(syscomm_msg_t *req_msg, code_t error_code, char *error_msg) {
    error(error_code, error_msg);
    syscomm_msg_error_t *msg = syscomm_msg_error_req_create(req_msg->id, error_code, error_msg);
    return __syscomm_send(&sys.comm, &msg->base);
}

static code_t __update_receive_async(syscomm_t *comm) {
    code_t result = CODE_SUCCESS;

    if (serializer_is_reading(&__msg_serializer)) {
        // check for timeout of current job, if no data has been received or job has not finished in the allotted time
        time_base_t elapsed = time_elapsed(__msg_serializer.rx_job.updated_ticks, hal_get_ticks(), TIME_PREC_TICKS, TIME_PREC_MS);
        if (elapsed > 2000) {
            error(CODE_TIMEOUT, "RX: message %i timed out after %i ms", __tx_queue->msg->id, elapsed);
            serializer_cancel_job(&__msg_serializer, &__msg_serializer.rx_job);
        } else if (!comm->use_irq_receive && comm->recv->can_read(comm->recv)) {
            // data is available, continue reading data and deserializing current job
            result = __syscomm_msg_deserialize_async(&__msg_serializer);
        }
    } else if (__msg_serializer.state == SERIALIZER_STATE_CANCELED) {
        // anything to do? should have already been reset
        error(CODE_INVALID_STATE, "serializer_state left canceled");
        serializer_reset_job(&__msg_serializer, &__msg_serializer.rx_job);
    } else if (!comm->use_irq_receive && comm->recv->can_read(comm->recv)) {
        // begin a new async read when data is available
        result = __syscomm_msg_deserialize_async(&__msg_serializer);
    } else if (__msg_serializer.state == SERIALIZER_STATE_IDLE && __msg_serializer.rx_job.is_finished) {
        warn("RX: serializer rx_job finished, but it's rx_job was not cleared.");
        serializer_reset_job(&__msg_serializer, &__msg_serializer.rx_job);
    }

    return result;
}

code_t syscomm_update(syscomm_t *comm) {
    if (comm->recv == NULL) {
        // skip if module does not support syscomm
        return CODE_SUCCESS;
    }

    if (__msg_serializer.is_async) {
        __update_receive_async(comm);
        // __update_send_async(comm);
    } else if (!comm->use_irq_receive && comm->recv != NULL) {
        if (comm->recv->can_read(comm->recv)) {
            return __syscomm_receive(comm);
        }
    }

    // dequeue and process up to 1 message per frame
    syscomm_msg_t *rx_msg = __dequeue_msg(&__rx_queue);
    if (rx_msg != NULL) {
        syscomm_msg_received(comm, rx_msg);

        if (rx_msg->was_allocated) {
            __syscomm_msg_dispose(rx_msg);
        }
    }

    return CODE_SUCCESS;
}

void syscomm_reg_msg_handler(const syscomm_msg_type_t *type, event_callback_t handler) {
    event_manager_subscribe(&sys.comm.rx_events, (void *)type, handler, NULL);
}

__attribute__((weak)) void *syscomm_error_msg_handler(syscomm_msg_t *msg, code_t error_code, char *error_msg, syscomm_msg_id_t req_msg_id) {
    info("received error msg response to req_msg_id=%i", req_msg_id);
    indent(1);
    error(error_code, strempty(error_msg) ? "(no error message provided)" : error_msg);
    indent(-1);
    return NULL;
}

__attribute__((weak)) code_t syscomm_msg_received(syscomm_t *comm, syscomm_msg_t *msg) {
    debug("syscomm_msg[%i], type=%s received", msg->id, syscomm_msg_name(msg->type));

#if CFG_SYS_SYSCOMM_REQUIRE_ACKS
    if (msg->type == SYSCOMM_MSG_ACK) {
        syscomm_msg_ack_t *ack = (syscomm_msg_ack_t*)msg;
        debug("received ack message, ack_msg_id=%i", ack->ack_msg_id);
        if (__tx_queue != NULL) {
            syscomm_msg_t *dq_msg = __dequeue_msg(ack->ack_msg_id);
            if (dq_msg == NULL) {
                return error(CODE_KEY_NOT_FOUND, "failed to find message id=%i in tx queue", ack->ack_msg_id);
            } else {
                debug("successfully dequeued sent message id=%i", ack->ack_msg_id);
                __syscomm_msg_dispose(dq_msg);
            }

            // if (__tx_queue->msg->id == ack->ack_msg_id) {
            //     __tx_queue->is_sent = false;
            // } else {
            //     warn("received ack %i does not match head of queue id=%i", ack->ack_msg_id, __tx_queue->msg->id);
            //     syscomm_msg_queue_t *current = __tx_queue;
            //     while (current != NULL) {
            //         if (current->msg->id == ack->ack_msg_id) {
            //             warn("found ack for message id=%i, was not front of queue", ack->ack_msg_id);

            //             break;
            //         }
            //         current = current->next;
            //     }
            // }
        } else {
            return error(CODE_INVALID_STATE, "received ack for message id=%i byt __tx_queue is empty", ack->ack_msg_id);
        }
        return CODE_SUCCESS;
    } 

    // TODO: only ack certain messages? add a flag to the message type?
    syscomm_ack(comm, msg);
#endif

    // handle any known system messages specifically
    if (msg->type == SYSCOMM_MSG_ERROR) {
        syscomm_msg_error_t *err_msg = (syscomm_msg_error_t *)msg;
        syscomm_error_msg_handler(msg, err_msg->error_code, err_msg->error_msg, err_msg->req_msg_id);
    // } else if (msg->type == SYSCOMM_MSG_PING) {
    //     syscomm_msg_ping_t *ping = (syscomm_msg_ping_t*)msg;
    //     debug("received ping message, cnt=%i", ping->ping_cnt);
    } else {
        // global msg handler
        event_emit(&comm->on_msg_receive, comm, msg);

        // msg type specific handlers
        event_manager_emit(&comm->rx_events, &msg->type, comm, msg);
    }
    
    return CODE_SUCCESS;
}

code_t syscomm_ack(syscomm_t *comm, syscomm_msg_t *msg) {
    debug("acknowledging message id=%i", msg->id);
    __ack.ack_msg_id = msg->id;
    return __syscomm_send(comm, &__ack.base);
}

#endif