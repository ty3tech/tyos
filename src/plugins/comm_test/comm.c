#include "t3/modules/comm/module.h"
#include "t3/io/irq.h"
#include "t3/rand.h"

time_prec_t __prec = TIME_PREC_MS;
time_base_t __send_delay;
time_base_t __send_elapsed;
unsigned int __send_count = 0;
byte_t msg_buf[32];
syscomm_msg_ping_t ping;

void __on_uart_rx(void *sender, void *args) {
    debug("__on_uart_rx");
    irq_t *irq = (irq_t *)sender;
    bytes_t *data = (bytes_t *)args;

    debug("received syscomm message: %s", data->buf);

    syscomm_msg_t *msg = (syscomm_msg_t *)data->buf;

    debug("msg type=%i, id=%i, timestamp=%i, size=%i", msg->type, msg->id, msg->timestamp, msg->size);

    if (msg->type == SYSCOMM_MSG_PING) {
        syscomm_msg_ping_t *ping = (syscomm_msg_ping_t *)msg->impl;

        debug("ping message, cnt=%i", ping->ping_cnt);
    }
}

void __generate_send() {
    debug("__generate_send");

    __send_elapsed = 0;
    __send_delay = rand_time(100, 2000);
}

void comm_init() {
    debug("comm_init");

    

    mod.uart = board_get_uart(mod.base.sys->board, 1);
    irq_enable(&mod.uart->irq_rx);

    event_subscribe(&mod.uart->irq_rx.on_trigger, &__on_uart_rx);
}

code_t comm_get_streams(stream_t **send, stream_t **recv) {
    *send = &mod.spi_tx->stream;
    *recv = &mod.spi_rx->stream;

    return CODE_SUCCESS;
}

void comm_start() {
    debug("comm_start");

    sys_comm_msg_init(&ping.base, &ping, 0, SYSCOMM_MSG_PING, NULL);

    __generate_send();
}

void comm_update() {
    debug("comm_update");

    __send_elapsed += time_convert(mod.base.sys->clk.elapsed, mod.base.sys->clk.prec, __prec);

    if (__send_elapsed >= __send_delay) {
        debug("sending syscomm message");

        sprintf(msg_buf, "syscomm message %d", __send_count);
        ping.ping_cnt = __send_count;
        ping.base.id = __send_count;

        // syscomm_msg_ping_t ping = {
        //     .base = {
        //         .sys_id = mod.base.sys->id,
        //         .id = __send_count,
        //         .type = SYSCOMM_MSG_PING,
        //         .timestamp = mod.base.sys->clk.elapsed,
        //         .size = sizeof(syscomm_msg_ping_t),
        //         .serialize = NULL,
        //         .impl = msg_buf
        //     },
        //     .ping_cnt = __send_count
        // };
        // ping.base.impl = &ping;
        
        sys_comm_send(&mod.base.sys->comm, &ping.base);

        __generate_send();
    }
}