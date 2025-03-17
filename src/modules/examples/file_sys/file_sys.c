#include "t3/modules/examples/file_sys/module.h"
#include "t3/core/stream.h"
#include "t3/io/uart.h"



static char __uart_buf[256];

static void __uart_stream_rx_handler(struct __event_t *event, void *sender, void *args, void *state) {
    stream_event_args_t *sargs = (stream_event_args_t *)args;
    stream_t *stream = sargs->stream;
    len_t read = stream_read(stream, __uart_buf, sargs->len);
    if (read > 0) {
        debug("read %d bytes from uart", read);

        if (__uart_buf[read - 1] != '\n') {
            warn("uart rx did not end with newline, adding one");
            __uart_buf[read] = '\n';
            read++;
        }
        if (__uart_buf[read] != 0) {
            __uart_buf[read] = 0;
            warn("uart rx was not null terminated");
        }
        
        verbose("UART_RX: %s", __uart_buf);
    } else {
        error(CODE_STREAM_NOT_READABLE, "failed to read from uart");
    }
}


code_t file_sys_init() {
    uart_t *uart = board_get_uart(sys.board, 0);
    if (uart == NULL) {
        return error(CODE_NOT_FOUND, "file_sys_init: failed to get uart");
    }
    uart_config_t uart_cfg = UART_CONFIG();
    uart_activate(uart,
        board_get_pin(sys.board, 0, PIN_NUM_SCHEME_GPIO), // tx
        board_get_pin(sys.board, 1, PIN_NUM_SCHEME_GPIO), // rx
        &uart_cfg);
    event_manager_subscribe(&uart->stream.events, &STREAM_EVENT_RX, __uart_stream_rx_handler, NULL);
    uart_irq_enable(uart, true, true);
    
    return CODE_SUCCESS;
}

code_t file_sys_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;

    return CODE_UNIMPLEMENTED;
}

code_t file_sys_start() {
    // TODO: called on first frame when the module should start functioning
    return CODE_SUCCESS;
}

code_t file_sys_update() {
    // TODO: called every frame while the module is still running
    return CODE_SUCCESS;
}

code_t file_sys_stop() {
    // TODO: called before the module is stopped, used to stop any running processes 
    // but should leave the module in a state where it can be started again
    return CODE_SUCCESS;
}

code_t file_sys_dispose() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}