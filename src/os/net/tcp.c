#include "t3/net/tcp.h"
#include "t3/bin.h"
#include "t3/time.h"
#include "t3/events.h"


#if HAL_CAPS(WIFI)
#if SYS_CAPS(NET_TCP)

__attribute__((weak)) code_t hal_tcp_conn_init(tcp_conn_t *self) {
    return CODE_SUCCESS;
}

typedef code_t(*stream_read_byte_t)(struct __stream *stream, byte_t *b);
typedef code_t(*stream_write_byte_t)(struct __stream *stream, byte_t *b);
typedef code_t(*stream_read_t)(struct __stream *stream, void *pdata, len_t size);
typedef code_t(*stream_write_t)(struct __stream *stream, void *pdata, len_t size);

static bool __stream_can_read(stream_t *stream) {
    tcp_conn_t *conn = (tcp_conn_t*)stream->impl;
    ring_buffer_t *rbuf = stream->input;
    return ring_buffer_can_read(rbuf);
}

static bool __stream_can_write(stream_t *stream) {
    tcp_conn_t *conn = (tcp_conn_t*)stream->impl;
    return conn->state == TCP_CONN_STATE_CONNECTED;
}

static code_t __stream_read(stream_t *stream, void *pdata, len_t size) {
    tcp_conn_t *conn = (tcp_conn_t*)stream->impl;
    ring_buffer_t *rbuf = stream->input;
    return ring_buffer_read(rbuf, pdata, size);
}

static code_t __stream_read_byte(stream_t *stream, byte_t *b) {
    tcp_conn_t *conn = (tcp_conn_t*)stream->impl;
    ring_buffer_t *rbuf = stream->input;
    return ring_buffer_read_byte(rbuf, b);
}

static code_t __stream_write(stream_t *stream, void *pdata, len_t size) {
    tcp_conn_t *conn = (tcp_conn_t*)stream->impl;
    return tcp_conn_send(conn, pdata, size);
}

static code_t __stream_write_byte(stream_t *stream, byte_t *b) {
    tcp_conn_t *conn = (tcp_conn_t*)stream->impl;
    return tcp_conn_send(conn, b, 1);
}

static void __def_config(tcp_conn_config_t *config) {
    config->connect_timeout_ms = TCP_CONN_DEF_TIMEOUT_MS;
};

void tcp_conn_init(tcp_conn_t *self) {
    __def_config(&self->config);
    self->ip_or_hostname = EMPTY_STR;
    self->impl = NULL;
    event_init(&self->on_connected);
    event_init(&self->on_disconnected);
    event_init(&self->on_sent);
    event_init(&self->on_received);
    event_init(&self->on_polled);
    event_init(&self->on_error);
    self->remote_addr = IP_ADDR_EMPTY;
    self->remote_port = 0;
    self->state = TCP_CONN_STATE_DISCONNECTED;

    stream_init(&self->stream);
    self->stream.can_read = __stream_can_read;
    self->stream.can_write = stream_caps_true;
    self->stream.can_seek = stream_caps_false;
    self->stream.read = __stream_read;
    self->stream.read_byte = __stream_read_byte;
    self->stream.write = __stream_write;
    self->stream.write_byte = __stream_write_byte;
    self->stream.impl = self;
    self->stream.input = ring_buffer_create(TCP_BUF_SIZE, NULL);
    self->stream.output = NULL;
    

    hal_tcp_conn_init(self);
}

code_t tcp_conn_connect_to(tcp_conn_t *self, const char *ip_or_hostname, net_port_t port) {
    self->ip_or_hostname = str(ip_or_hostname);
    self->remote_port = port;
    return hal_tcp_conn_connect(self);
}

code_t tcp_conn_connect(tcp_conn_t *self) {
    return hal_tcp_conn_connect(self);
}

code_t tcp_conn_send(tcp_conn_t *conn, void *buf, len_t len) {
    return hal_tcp_conn_send(conn, buf, len);
}

code_t tcp_conn_disconnect(tcp_conn_t *conn) {
    return hal_tcp_conn_disconnect(conn);
}

code_t tcp_conn_update(tcp_conn_t *conn) {
    return hal_tcp_conn_update(conn);
}

void tcp_conn_set_state(tcp_conn_t *conn, tcp_conn_state_t state) {
    tcp_conn_state_t prev_state = conn->state;
    conn->state = state;
    conn->state_time = get_ticks();
    event_emit(&conn->on_state_changed, conn, &prev_state);
}

#endif
#endif