#include "t3/log.h"
#include "t3/sys/comm.h"
#include "t3/sys/os.h"


void sys_comm_init(syscomm_t *comm, stream_t *send, stream_t *recv) {
    debug("sys_comm_init");

    comm->send = send;
    comm->recv = recv;
    event_init(&comm->on_msg_receive);
}

void sys_comm_msg_init(syscomm_msg_t *msg, void *impl, syscomm_msg_id_t id, syscomm_msg_type_t type, bytes_t (*serialize)(syscomm_msg_t *msg)) {
    debug("sys_comm_msg_init");

    msg->sys_id = sys.id;
    msg->id = id;
    msg->type = type;
    msg->timestamp = 0;
    msg->serialize = serialize;
    msg->impl = impl;
    msg->size = sizeof(impl);
}

code_t sys_comm_send(syscomm_t *comm, syscomm_msg_t *msg) {
    debug("sys_comm_send");

    bytes_t data;
    if (msg->serialize != NULL) {
        data = msg->serialize(msg);
    } else if (msg->size > 0) {
        data.len = msg->size;
        data.buf = (byte_t*)msg->impl;
    } else {
        raise_error_msgf("failed to serialize syscomm message id=%i, type=%i. no serialization function or size provided", msg->id, msg->type);
    }

    debug("sending syscomm message, len %i: %s", data.len, data.buf);
    int written = stream_write(comm->send, data.buf, data.len);

    if (written != data.len) {
        raise_error_msgf("failed to send complete syscomm message, %i / %i bytes written", written, data.len);
        return CODE_ERROR;
    } else {
        return CODE_SUCCESS;
    }
}