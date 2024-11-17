#include "t3/modules/comm/module.h"
#include "t3/io/board.h"
#include "t3/io/irq.h"
#include "t3/io/uart.h"
#include "t3/core/events.h"
#include "t3/rand.h"

time_prec_t __prec = TIME_PREC_MS;
time_base_t __rx_msg_delay = 2000;
time_base_t __rx_elapsed;
unsigned int __send_count = 0;
unsigned int __rx_count = 0;
byte_t msg_buf[32];

void *__on_syscomm_rx(event_t *event, void *sender, void *args) {
    debug("__on_uart_rx");

    __syscomm_receive(&sys.comm);

    // __rx_count++;
    // irq_t *irq = (irq_t *)sender;
    // bytes_t *data = (bytes_t *)args;

    // debug("received syscomm message size=%i: %s", data->size, data->buf);

    // syscomm_msg_t *msg = (syscomm_msg_t *)data->buf;

    // debug("msg type=%i, id=%i, timestamp=%i", msg->type, msg->id, msg->timestamp);

    // if (msg->type == SYSCOMM_MSG_PING) {
    //     syscomm_msg_ping_t *ping = (syscomm_msg_ping_t *)msg->impl;

    //     debug("ping message, cnt=%i", ping->ping_cnt);
    // }
}


code_t __receive_messages() {
    debug("__receive_messages");

    mod.cs->value.set(mod.cs, false);
    time_base_t elapsed = 0;

    while (sys.state != OS_STATE_STOPPED) {
        if (sys.state == OS_STATE_RUNNING) {
            if (__syscomm_receive(&mod.base.sys->comm) == CODE_SUCCESS) {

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

    mod.uart_rx = board_get_uart(mod.base.sys->board, 1);
    mod.uart_rx->tx = board_claim_pin(mod.base.sys->board, 8);
    mod.uart_rx->rx = board_claim_pin(mod.base.sys->board, 9);
    uart_init_inst(mod.uart_rx, 1);

    irq_enable(&mod.uart_rx->irq_rx);
    event_subscribe(&mod.uart_rx->irq_rx.on_trigger, __on_syscomm_rx);
    // mod.spi_rx = board_get_spi(mod.base.sys->board, 1);

    // spi_init_inst_num(mod.spi_rx, 1);
    
    // mod.spi_rx->config.mode = SPI_MODE_SLAVE;
    // spi_configure(mod.spi_rx);


    // irq_enable(&mod.spi_rx->irq_rx);

    // event_subscribe(&mod.spi_rx->irq_rx.on_trigger, &__on_syscomm_rx);
}

code_t comm_get_streams(stream_t **send, stream_t **recv) {
    // *send = &mod.spi_tx->stream;
    // *recv = &mod.spi_rx->stream;
    *recv = &mod.uart_rx->stream;
    return CODE_SUCCESS;
}

void comm_start() {
    debug("comm_start");

    // syscomm_msg_init(&ping.base, &ping, 0, SYSCOMM_MSG_PING, sizeof(syscomm_msg_ping_t), NULL);

    // proc_run_async(&mod.proc_rx);
}

void comm_update() {
    __rx_elapsed += time_convert(mod.base.sys->clk.elapsed, mod.base.sys->clk.prec, __prec);

    if (__rx_elapsed >= __rx_msg_delay) {
        debug("recieved %i total messages", __rx_count);
        __rx_elapsed = 0;
    }

    // __syscomm_receive(&mod.base.sys->comm);


    // while (mod.spi_rx->cs->value.get(mod.spi_rx->cs) == false) {
    //     __syscomm_receive(&mod.base.sys->comm);
    // }
}