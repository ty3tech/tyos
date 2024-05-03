#include "t3/log.h"
#include "t3/serialization.h"
#include "t3/sys/comm.h"
#include "t3/sys/os.h"
#include <assert.h>
#include "t3/lib/hashit/hashit.h"
#include "t3/sys/messages/ping.h"


#define MSG_BUF_SIZE 256
#define MSG_HEAD_SIZE 38
static unsigned int __msg_footer = 0x3b94d5a7;


byte_t __rx_buf[MSG_BUF_SIZE];
bytes_t __rx_data = {
    .buf = __rx_buf,
    .size = MSG_BUF_SIZE,
};

byte_t __serializer_buf[MSG_BUF_SIZE];
bytes_t __serializer_data = {
    .buf = __serializer_buf,
    .size = MSG_BUF_SIZE,
};

syscomm_msg_id_t __syscomm_msg_id = 0;
hash_t __syscomm_msg_reg = NULL;
syscomm_msg_t __receive_head;

#define REG(type) \
    syscomm_msg_def_t *reg = sys_comm_msg_get_def(type); \
    if (reg == NULL) { \
        error(CODE_INAVLID_DATA, "msg has unknown type code: %i", type); \
        return CODE_INAVLID_DATA; \
    }
    // assert(reg != NULL)


int __syscomm_msg_id_cmp(void *a, void *b) {
    return (syscomm_msg_id_t)a - (syscomm_msg_id_t)b;
}

static bool __validate(code_t code) {
    if (code != CODE_SUCCESS) {
        error(code, "syscomm error, code=%i", code);
        return false;
    } else {
        return true;
    }
}

__attribute__((constructor)) void __syscomm_msg_reg_init() {
    if (__syscomm_msg_reg == NULL) {
        // we will need the serializer initialized to calculate msg sizes
        serializer_init(&sys.comm.msg_serializer, &__serializer_data);
        __syscomm_msg_reg = hashit_create(sizeof(syscomm_msg_def_t) * SYSCOMM_MSG_UNKNOWN, sizeof(syscomm_msg_id_t), NULL, &__syscomm_msg_id_cmp, CHAIN_H);
        debug("syscomm msg registry initialized");
    }
}

void __calc_msg_size(syscomm_msg_def_t *def, void *impl) {
    serializer_begin_write(&sys.comm.msg_serializer, def->size * 2);
    def->serialize(impl, &sys.comm.msg_serializer);
    bytes_t *data = serializer_end_write(&sys.comm.msg_serializer);
    def->size = data->size;
    debug("calculated msg type=%i, size=%i", def->msg_type, def->size);
}

void sys_comm_init(syscomm_t *comm, stream_t *send, stream_t *recv) {
    debug("sys_comm_init");

    comm->send = send;
    comm->recv = recv;
    event_init(&comm->on_msg_receive);
}

void sys_comm_msg_init(syscomm_msg_t *msg, void *impl, syscomm_msg_type_t type) {
    debug("sys_comm_msg_init");

    msg->sys_id = sys.id;
    msg->id = __syscomm_msg_id++;
    msg->type = type;
    msg->timestamp = sys.clk.ticks;
    msg->impl = impl;

    // TODO: abstract hashit implementation
    syscomm_msg_def_t *reg = hashit_lookup(__syscomm_msg_reg, &type);
}

code_t sys_comm_msg_register(syscomm_msg_def_t *def, void *impl) {
    if (__syscomm_msg_reg == NULL) {
        __syscomm_msg_reg_init();
    }

    if (def->serialize == NULL || def->deserialize == NULL) {
        raise_error_msgf("syscomm_msg type=%i did not provide serialization functions", def->msg_type);
        return CODE_INAVLID_PARAMETER;
    }
    
    __calc_msg_size(def, impl);

    if (hashit_insert(__syscomm_msg_reg, (int*)def->msg_type, def) == 0) {
        debug("syscomm_msg registered, type=%i, size=%i", def->msg_type, def->size);
        return CODE_SUCCESS;
    } else {
        warn("failed to register syscomm message type %i", def->msg_type);
        return CODE_ERROR;
    }
}

syscomm_msg_def_t *sys_comm_msg_get_def(syscomm_msg_type_t type) {
    return hashit_lookup(__syscomm_msg_reg, (int*)type);
}

bytes_t *syscomm_msg_serialize(syscomm_msg_t *msg, serializer_t *serializer) {
    syscomm_msg_def_t *reg = sys_comm_msg_get_def(msg->type);
    if (reg == NULL) {
        error(CODE_INAVLID_DATA, "msg has unregistered type code: %i", msg->type); \
        return NULL;
    }

    serializer_init(serializer, sys.comm.send->output);
    serializer_begin_write(serializer, reg->size);
    serializer_write(serializer, "sys_id", BINN_UNSIGNED_INT, &msg->sys_id, sizeof(msg->sys_id));
    serializer_write(serializer, "id", BINN_UNSIGNED_INT, &msg->id, sizeof(msg->id));
    serializer_write(serializer, "type", BINN_UNSIGNED_INT, &msg->type, sizeof(msg->type));
    serializer_write(serializer, "timestamp", BINN_UNSIGNED_INT, &msg->timestamp, sizeof(msg->timestamp));
    serializer_write(serializer, "size", BINN_UNSIGNED_INT, &reg->size, MSG_HEAD_SIZE + sizeof(reg->size));
    
    if (reg->serialize != NULL) {
        reg->serialize(msg->impl, serializer);
    } else {
        warn("no serialization function provided for syscomm message id=%i, type=%i", msg->id, msg->type);
    }

    serializer_write(serializer, "footer", BINN_UNSIGNED_INT, &__msg_footer, sizeof(__msg_footer));

    bytes_t *result = serializer_end_write(serializer);

    if (result->size != MSG_HEAD_SIZE + sizeof(reg->size)) {
        warn("serialized syscomm message size mismatch, expected %i, got %i", MSG_HEAD_SIZE + sizeof(reg->size), result->size);
    }

    return result;
}

syscomm_msg_t *syscomm_msg_deserialize(serializer_t *serializer, bytes_t *data) {
    if (data == NULL) {
        data = sys.comm.send->input;
    }
    syscomm_msg_t *msg = &__receive_head; //(syscomm_msg_t*)malloc(data->size);

    if (!__validate(serializer_begin_read(serializer, data)) ||
        !__validate(serializer_read(serializer, "sys_id", BINN_UNSIGNED_INT, &msg->sys_id)) ||
        !__validate(serializer_read(serializer, "id", BINN_UNSIGNED_INT, &msg->id)) ||
        !__validate(serializer_read(serializer, "type", BINN_UNSIGNED_INT, &msg->type)) ||
        !__validate(serializer_read(serializer, "timestamp", BINN_UNSIGNED_INT, &msg->timestamp)) ||
        !__validate(serializer_end_read(serializer))) {
            return NULL;
        }

    return msg;
}

code_t sys_comm_send(syscomm_t *comm, syscomm_msg_t *msg) {
    bytes_t *data = syscomm_msg_serialize(msg, &comm->msg_serializer);

    debug("sending syscomm message, size %i: %s", data->size, data->buf);
    int written = comm->send->write(comm->send, data);

    code_t result;

    if (written != data->size) {
        raise_error_msgf("failed to send complete syscomm message, %i / %i bytes written", written, data->size);
        result = CODE_ERROR;
    } else {
        result = CODE_SUCCESS;
    }

    return result;
}

code_t sys_comm_receive(syscomm_t *comm) {
    int total = 0;
    int read = 0;
    bytes_t *data = comm->recv->input;
    // bin_reader_t reader = { .data = data, .pos = 0 };
    // bytes_t *reader = bytes_view(data, 0, data->size);
    byte_t b = 0;
    code_t code;
    stopwatch_timer_t timer = {0};
    stopwatch_timer_init(&timer, &sys.clk, "syscomm_rx", 2, TIME_PREC_S, true);

    while (read < MSG_HEAD_SIZE) {
        code = comm->recv->read_byte(comm->recv, &b);
        if (code == CODE_SUCCESS) {
            data->buf[read++] = b;
        } else {
            if (stopwatch_timer_has_elapsed(&timer)) {
                error(code, "error receiving byte %i from stream", read);
                return code;
            }
        }
    }

    debug("received syscomm message, size %i: %s", read, data->buf);

    syscomm_msg_t *msg = syscomm_msg_deserialize(&comm->msg_serializer, data);

    if (msg == NULL) {
        error(CODE_ERROR, "failed to deserialize syscomm msg: %s", data->buf);
        return CODE_ERROR;
    }

    syscomm_msg_def_t *reg = sys_comm_msg_get_def(msg->type);
    if (reg == NULL) {
        error(CODE_INAVLID_DATA, "msg has unregistered type code: %i", msg->type); \
        return CODE_INAVLID_DATA;
    }

    if (reg->size_variable) {
        // dynamically read until end, "magic footer?"
    }

    int end = MSG_HEAD_SIZE + reg->size;
    while (read < end) {
        code = data->buf[read++] = comm->recv->read_byte(comm->recv, &b);
        
        if (code == CODE_SUCCESS) {
            data->buf[read++] = b;
        } else {
            error(code, "error receiving byte %i from stream", read);
            return code;
        }
    }
    
    if (reg->deserialize != NULL) {
        reg->deserialize(msg, &comm->msg_serializer);
    } else {
        warn("no deserialization function provided for syscomm message id=%i, type=%i", msg->id, msg->type);
    }

    return sys_comm_msg_received(comm, msg);
}

__attribute__((weak)) code_t sys_comm_msg_received(syscomm_t *comm, syscomm_msg_t *msg) {
    debug("sys_comm_msg_received");

    // handle any known system messages
    if (msg->type == SYSCOMM_MSG_PING) {
        syscomm_msg_ping_t *ping = (syscomm_msg_ping_t*)msg->impl;
        debug("received ping message, cnt=%i", ping->ping_cnt);
    } else {
        // emit event for unknown message
        event_emit(&comm->on_msg_receive, comm, msg);
    }

    return CODE_SUCCESS;
}