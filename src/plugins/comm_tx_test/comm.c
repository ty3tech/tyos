#include "t3/modules/comm/module.h"
#include "t3/io/board.h"
#include "t3/io/uart.h"
#include "t3/io/irq.h"
#include "t3/rand.h"
#include "t3/sys/messages/ping.h"

time_prec_t __prec = TIME_PREC_MS;
time_base_t __send_delay;
time_base_t __send_elapsed;
unsigned int __send_count = 0;
byte_t msg_buf[32];
syscomm_msg_ping_t ping;


void __generate_send() {
    __send_elapsed = 0;
    __send_delay = 2000; // rand_time(5000, 5000);

    debug("__generate_send, delay=%lf", __send_delay);
}

void comm_init() {
    debug("comm_init");

    mod.uart_tx = board_get_uart(mod.base.sys->board, 1);
    mod.uart_tx->tx = board_get_pin(mod.base.sys->board, 4);
    mod.uart_tx->rx = board_get_pin(mod.base.sys->board, 5);
    uart_init_inst(mod.uart_tx, 1, NULL);
    
    
    // mod.spi_tx = board_get_spi(mod.base.sys->board, 0);

    // spi_init_inst_num(mod.spi_tx, 0);
    
    // mod.spi_tx->config.mode = SPI_MODE_MASTER;
    // spi_configure(mod.spi_tx);


    // mod.uart = board_get_uart(mod.base.sys->board, 1);
    // irq_enable(&mod.uart->irq_rx);

}

code_t comm_get_streams(stream_t **send, stream_t **recv) {
    *send = &mod.uart_tx->stream;
    // *send = &mod.spi_tx->stream;

    return CODE_SUCCESS;
}

void comm_start() {
    debug("comm_start");

    sys_comm_msg_ping_init(&ping, 0);

    // proc_run_async(&mod.proc_rx);
    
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

        // mod.spi_tx->cs->value.set(mod.spi_tx->cs, false);
        
        sys_comm_send(&mod.base.sys->comm, &ping.base);

        // mod.spi_tx->cs->value.set(mod.spi_tx->cs, true);

        __send_count++;

        __generate_send();
    }
}