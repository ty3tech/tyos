#include "t3/log.h"
#include "t3/sys/comm.h"
#include "t3/sys/os.h"
#include <assert.h>
#include "t3/lib/hashit/hashit.h"
#include "t3/sys/messages/ping.h"


#define MSG_BUF_SIZE 256


byte_t __rx_buf[MSG_BUF_SIZE];
bytes_t __rx_data = {
    .buf = __rx_buf,
    .len = MSG_BUF_SIZE,
};

byte_t __serializer_buf[MSG_BUF_SIZE];
bytes_t __serializer_data = {
    .buf = __serializer_buf,
    .len = MSG_BUF_SIZE,
};

syscomm_msg_id_t __syscomm_msg_id = 0;
hash_t __syscomm_msg_reg = NULL;

#define REG(type) \
    syscomm_msg_def_t *reg = sys_comm_msg_get_def(type); \
    assert(reg != NULL)


int __syscomm_msg_id_cmp(void *a, void *b) {
    return (syscomm_msg_id_t)a - (syscomm_msg_id_t)b;
}

__attribute__((constructor)) void __syscomm_msg_reg_init() {
    if (__syscomm_msg_reg == NULL) {
        __syscomm_msg_reg = hashit_create(sizeof(syscomm_msg_def_t) * SYSCOMM_MSG_UNKNOWN, sizeof(syscomm_msg_id_t), NULL, &__syscomm_msg_id_cmp, CHAIN_H);
        debug("syscomm msg registry initialized");
    }
}

void sys_comm_init(syscomm_t *comm, stream_t *send, stream_t *recv) {
    debug("sys_comm_init");

    comm->send = send;
    comm->recv = recv;
    event_init(&comm->on_msg_receive);
    serializer_init(&comm->msg_serializer, &__serializer_data);
}

void sys_comm_msg_init(syscomm_msg_t *msg, void *impl, syscomm_msg_type_t type) {
    debug("sys_comm_msg_init");

    msg->sys_id = sys.id;
    msg->id = __syscomm_msg_id++;
    msg->type = type;
    msg->timestamp = sys.clk.ticks;
    msg->impl = impl;

    syscomm_msg_def_t *reg = hashit_lookup(__syscomm_msg_reg, &type);
}

code_t sys_comm_msg_register(syscomm_msg_def_t *def) {
    if (__syscomm_msg_reg == NULL) {
        __syscomm_msg_reg_init();
    }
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
    REG(msg->type);

    serializer_begin_write(serializer, reg->size);
    serializer_write(serializer, "sys_id", BINN_UNSIGNED_INT, &msg->sys_id, sizeof(msg->sys_id));
    serializer_write(serializer, "id", BINN_UNSIGNED_INT, &msg->id, sizeof(msg->id));
    serializer_write(serializer, "type", BINN_UNSIGNED_INT, &msg->type, sizeof(msg->type));
    serializer_write(serializer, "timestamp", BINN_UNSIGNED_INT, &msg->timestamp, sizeof(msg->timestamp));
    serializer_write(serializer, "size", BINN_UNSIGNED_INT, &reg->size, sizeof(reg->size));
    
    if (reg->serialize != NULL) {
        reg->serialize(msg, serializer);
    } else {
        warn("no serialization function provided for syscomm message id=%i, type=%i", msg->id, msg->type);
    }

    return serializer_end_write(serializer);
}

syscomm_msg_t *syscomm_msg_deserialize(serializer_t *serializer) {
    bytes_t *data = serializer->data;
    binn_load_ex(data->buf, data->len, &serializer->bin);
    binn *obj = &serializer->bin;
    syscomm_msg_t *msg = (syscomm_msg_t*)malloc(sizeof(syscomm_msg_t));
    REG(msg->type);

    int read = 0;

    binn_object_get(obj, "sys_id", BINN_UNSIGNED_INT, &msg->sys_id, &read);
    binn_object_get(obj, "id", BINN_UNSIGNED_INT, &msg->id, &read);
    binn_object_get(obj, "type", BINN_UNSIGNED_INT, &msg->type, &read);
    binn_object_get(obj, "timestamp", BINN_UNSIGNED_INT, &msg->timestamp, &read);
    binn_object_get(obj, "size", BINN_UNSIGNED_INT, &reg->size, &read);

    switch (msg->type) {
        case SYSCOMM_MSG_PING:
            syscomm_msg_ping_t *ping = (syscomm_msg_ping_t*)malloc(sizeof(syscomm_msg_ping_t));
            binn_object_get(obj, "ping_cnt", BINN_UNSIGNED_INT, &ping->ping_cnt, NULL);
            msg->impl = ping;
            break;
        default:
            warn("unknown syscomm message type %i", msg->type);
            break;
    }

    binn_free(obj);

    return msg;
}

code_t sys_comm_send(syscomm_t *comm, syscomm_msg_t *msg) {
    bytes_t *data = syscomm_msg_serialize(msg, &comm->msg_serializer);

    // if (msg->serialize != NULL) {
    //     data = comm->send->output = msg->serialize(msg, comm->send->output);
    // } else if (msg->size > 0) {
    //     data = bytes_alloc(msg->size);
    //     data->len = msg->size;
    //     data->buf = (byte_t*)msg->impl;
    // } else {
    //     raise_error_msgf("failed to serialize syscomm message id=%i, type=%i. no serialization function or size provided", msg->id, msg->type);
    //     return CODE_ERROR;
    // }

    // byte_t *tmp = msg->impl;

    debug("sending syscomm message, len %i: %s", comm->msg_serializer.bin.used_size, data->buf);
    int written = comm->send->write(comm->send, data);

    code_t result;

    if (written != data->len) {
        raise_error_msgf("failed to send complete syscomm message, %i / %i bytes written", written, data->len);
        result = CODE_ERROR;
    } else {
        result = CODE_SUCCESS;
    }

    // if (data != comm->send->output) {
    //     bytes_free(data);
    // }

    return result;
}

code_t sys_comm_receive(syscomm_t *comm) {
    int total = 0;
    int read = 0;

    while(1) {
        read = comm->recv->read(comm->recv, &__rx_data);
        // read = comm->recv->read(comm->recv, __rx_buf + read, __rx_buf_len - read);

        if (read > 0) {
            total += read;
            debug("received syscomm message chunk, len=%i", read);

            if (read >= __rx_data.len) {
                // keep reading
                bytes_realloc(&__rx_data, __rx_data.len + MSG_BUF_SIZE);
            } else {
                break;
            }
        } else {
            break;
        }
    }
    
    if (total > 0) {
        debug("received syscomm message, len %i: %s", read, __rx_buf);

        return sys_comm_msg_received(comm, (syscomm_msg_t*)__rx_buf);
    } else {
        return CODE_NO_DATA;
    }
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