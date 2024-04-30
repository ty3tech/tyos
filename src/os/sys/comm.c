#include "t3/log.h"
#include "t3/sys/comm.h"
#include "t3/sys/os.h"

#define RX_BUF_SIZE 256

byte_t __rx_buf[RX_BUF_SIZE];
bytes_t __rx_data = {
    .buf = __rx_buf,
    .len = RX_BUF_SIZE,
};

void sys_comm_init(syscomm_t *comm, stream_t *send, stream_t *recv) {
    debug("sys_comm_init");

    comm->send = send;
    comm->recv = recv;
    event_init(&comm->on_msg_receive);
}

void sys_comm_msg_init(syscomm_msg_t *msg, void *impl, syscomm_msg_id_t id, syscomm_msg_type_t type, size_t size, bytes_t (*serialize)(syscomm_msg_t *msg)) {
    debug("sys_comm_msg_init");

    msg->sys_id = sys.id;
    msg->id = id;
    msg->type = type;
    msg->timestamp = 0;
    msg->serialize = serialize;
    msg->impl = impl;
    msg->size = size;
}


code_t sys_comm_send(syscomm_t *comm, syscomm_msg_t *msg) {
    bytes_t data;
    if (msg->serialize != NULL) {
        data = msg->serialize(msg);
    } else if (msg->size > 0) {
        data.len = msg->size;
        data.buf = (byte_t*)msg->impl;
    } else {
        raise_error_msgf("failed to serialize syscomm message id=%i, type=%i. no serialization function or size provided", msg->id, msg->type);
        return CODE_ERROR;
    }

    byte_t *tmp = msg->impl;

    debug("sending syscomm message, len %i: %s", data.len, data.buf);
    int written = comm->send->write(comm->send, &data);

    if (written != data.len) {
        raise_error_msgf("failed to send complete syscomm message, %i / %i bytes written", written, data.len);
        return CODE_ERROR;
    } else {
        return CODE_SUCCESS;
    }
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
                bytes_realloc(&__rx_data, __rx_data.len + RX_BUF_SIZE);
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