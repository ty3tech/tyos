#include "t3/modules/tests/wifi/module.h"



#if TEST_ENABLE_TCP_CLIENT

static tcp_client_t __conn;
static id32_t __restart_func_id = 0;


//======== TCP_CONNECTION ========//
static void __start_tcp_connection(void *state) {
    tcp_client_t *conn = state;
    code_t result = tcp_client_connect(&__conn);

    if (result != CODE_SUCCESS) {
        error(result, "failed to connect to remote host");
        __restart_func_id = os_rereg_timed_func(__restart_func_id, to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, __start_tcp_connection, conn);
    }
}

static void *__tcp_conn_state_changed(event_t *event, void *sender, void *args, void *state) {
    tcp_client_t *conn = sender;
    ip_conn_state_t prev_state = *(ip_conn_state_t*)args;
    debug("tcp connection state changed from %i to %i", prev_state, conn->state);

    if (conn->state == IP_CONN_STATE_DISCONNECTED) {
        __restart_func_id = os_rereg_timed_func(__restart_func_id, to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, __start_tcp_connection, conn);
    }
    return NULL;
}

static void *__tcp_conn_connected(event_t *event, void *sender, void *args, void *state) {
    tcp_client_t *conn = sender;
    debug("tcp connection established!");

    tcp_client_disconnect(conn);
    return NULL;
}


void init_tcp_client_test() {
    tcp_client_init(&__conn);
    event_subscribe(&__conn.on_state_changed, __tcp_conn_state_changed, NULL);
    event_subscribe(&__conn.on_connected, __tcp_conn_connected, NULL);
}

void update_tcp_client_test() {
    if (__conn.state > IP_CONN_STATE_DISCONNECTED) {
        tcp_client_update(&__conn);
    }
}

#endif
