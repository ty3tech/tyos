#include "t3/modules/comm/module.h"
#include "t3/io/board.h"
#include "t3/io/irq.h"
#include "t3/rand.h"

time_prec_t __prec = TIME_PREC_MS;
time_base_t __send_delay;
time_base_t __send_elapsed;
unsigned int __send_count = 0;
byte_t msg_buf[32];
syscomm_msg_ping_t ping;

void __on_syscomm_rx(void *sender, void *args) {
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
    __send_elapsed = 0;
    __send_delay = rand_time(2000, 4000);

    debug("__generate_send, delay=%lf", __send_delay);
}

code_t __receive_messages() {
    debug("__receive_messages");

    mod.cs->value.set(mod.cs, false);
    time_base_t elapsed = 0;

    while (sys.state != OS_STATE_STOPPED) {
        if (sys.state == OS_STATE_RUNNING) {
            if (sys_comm_receive(&mod.base.sys->comm) == CODE_SUCCESS) {

            } else {

            }
        } else {
            warn("sys state is not running");
            sleep_ticks(10);
        }

        elapsed += sys.clk.elapsed;

        if (time_convert(elapsed, sys.clk.prec, TIME_PREC_S) >= 2) {
            debug("receive proc still alive");
            elapsed = 0;
        }
    }

    mod.cs->value.set(mod.cs, true);

    return CODE_SUCCESS;
}

void comm_init() {
    debug("comm_init");

    mod.spi_tx = board_get_spi(mod.base.sys->board, 0);
    mod.spi_rx = board_get_spi(mod.base.sys->board, 1);

    spi_init_inst_num(mod.spi_tx, 0);
    spi_init_inst_num(mod.spi_rx, 1);
    
    // mod.spi_rx->config.mode = SPI_MODE_SLAVE;
    // spi_configure(mod.spi_rx);

    // mod.spi_tx->config.mode = SPI_MODE_MASTER;
    // spi_configure(mod.spi_tx);

    irq_enable(&mod.spi_rx->irq_rx);

    mod.cs = board_get_pin(mod.base.sys->board, 2);

    // mod.uart = board_get_uart(mod.base.sys->board, 1);
    // irq_enable(&mod.uart->irq_rx);

    event_subscribe(&mod.spi_rx->irq_rx.on_trigger, &__on_syscomm_rx);

    proc_init(&mod.proc_rx, 0, 1, &__receive_messages);
}

code_t comm_get_streams(stream_t **send, stream_t **recv) {
    *send = &mod.spi_tx->stream;
    *recv = &mod.spi_rx->stream;

    return CODE_SUCCESS;
}

void comm_start() {
    debug("comm_start");

    sys_comm_msg_init(&ping.base, &ping, 0, SYSCOMM_MSG_PING, sizeof(syscomm_msg_ping_t), NULL);

    proc_run_async(&mod.proc_rx);
    
    __generate_send();
}

void comm_update() {
    // debug("comm_update");

    __send_elapsed += time_convert(mod.base.sys->clk.elapsed, mod.base.sys->clk.prec, __prec);

    if (__send_elapsed >= __send_delay) {
        debug("sending syscomm message");

        sprintf(msg_buf, "syscomm message %d", __send_count);
        ping.ping_cnt = __send_count;
        ping.base.id = __send_count;
        ping.base.timestamp = mod.base.sys->clk.elapsed;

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

        // bytes_t *data_in = (bytes_t*)mod.base.sys->comm.recv->input;

        // sys_comm_msg_received(&mod.base.sys->comm, (syscomm_msg_t*)data_in->buf);
        // sys_comm_receive(&mod.base.sys->comm);

        __send_count++;

        __generate_send();
    }
}