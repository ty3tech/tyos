#include "t3/modules/tsh/module.h"
#include "t3/io/uart.h"


static cli_reader_t __cli_reader;
static cli_writer_t __cli_writer;
tsh_session_t sh_local;
// set once the cli is set up, tsh_update() polls it from then on
static bool __cli_ready = false;


static code_t __init_uart_iface(stream_t **out_stream) {
    uart_t *uart = board_get_uart(sys.board, TSH_CLI_UART_INST);
    if (uart == NULL) {
        return error(CODE_NOT_FOUND, "file_sys_init: failed to get uart");
    }
    uart_config_t uart_cfg = UART_CONFIG();
    uart_cfg.baud = TSH_CLI_UART_BAUD;
    // uart_cfg.use_fifo = false;
    // a terminal needs CR LF to start a new line, the cli writes LF
    uart_cfg.translate_crlf = true;
    uart_activate(uart,
        board_get_pin(sys.board, TSH_CLI_UART_TX, PIN_NUM_SCHEME_GPIO), // tx
        board_get_pin(sys.board, TSH_CLI_UART_RX, PIN_NUM_SCHEME_GPIO), // rx
        &uart_cfg);
    // event_manager_subscribe(&uart->stream.events, &STREAM_EVENT_RX, __uart_stream_rx_handler, NULL);
    uart_irq_enable(uart, true, true);

    if (out_stream != NULL) {
        *out_stream = &uart->stream;
    }
    return CODE_SUCCESS;
}

static stream_t *__init_comm_iface() {
    // TODO: other comm interface initialization
    stream_t *comm_stream = NULL;
    if_not_try(__init_uart_iface(&comm_stream)) {
        error(CODE_NOT_FOUND, "tsh_init: failed to init UART comm interface");
        return NULL;
    }

    return comm_stream;
}

static void __cli_reader_unknown_handler(event_args_t *eargs) {
    cli_reader_t *cli_reader = (cli_reader_t *)eargs->state;
    cli_msg_t *msg = (cli_msg_t *)eargs->args;

    error(CODE_INVALID_ARGS, "received unknown cmd or msg: %s", msg->name);
}

code_t tsh_init() {
    hashtable_config_t ht_cfg = HASHTABLE_CONFIG();
    ht_cfg.key_type = HASHTABLE_KEY_STR;
    ht_cfg.init_capacity = 8;
    hashtable_init(&sh_local.state, &ht_cfg);
    
    // TODO: other comm interface initialization
    stream_t *comm_stream = __init_comm_iface();
    if (comm_stream == NULL) {
        return error(CODE_NOT_FOUND, "tsh_init: failed to get comm stream");
    }

    cli_reader_config_t cli_cfg = CLI_READER_CONFIG();
    cli_cfg.auto_invoke_cmds = true;
    cli_cfg.auto_parse_cmds = true;
    // tsh_update() polls the reader
    cli_cfg.auto_update = false;
    // terminals send CR for enter, scripts usually LF
    cli_cfg.line_ending = CLI_LINE_ENDING_ANY;
    try_fail(cli_reader_init(&__cli_reader, comm_stream, &cli_cfg));

    cli_writer_config_t writer_cfg = CLI_WRITER_CONFIG();
    try_fail(cli_writer_init(&__cli_writer, comm_stream, &writer_cfg));
    
    cli_init(&sh_local.cli, &__cli_reader, &__cli_writer);
    sh_local.cli.echo = TSH_CLI_ECHO;
    sh_local.cli.prompt = TSH_CLI_PROMPT;

    // event_subscribe(&file_sys_tsh.cli_reader.on_receive, __cli_reader_receive_handler, &file_sys_tsh.cli_reader);
    // event_subscribe(&file_sys_tsh.cli_reader.on_cmd, __cli_reader_cmd_handler, &file_sys_tsh.cli_reader);
    event_subscribe(&__cli_reader.on_unknown_msg, __cli_reader_unknown_handler, &__cli_reader);
    __cli_ready = true;
    
    return CODE_SUCCESS;
}

code_t tsh_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;

    return CODE_UNIMPLEMENTED;
}

code_t tsh_start() {
    // TODO: called on first frame when the module should start functioning
    return CODE_SUCCESS;
}

code_t tsh_enable(bool enabled) {
    // TODO: called when the system is suspending or resuming the module
    // this is a good place to enable or disable any hardware components
    // or other resources that are not needed when the module is not running
    // this is also a good place to start or stop any threads that are not needed
    // when the module is not running
    return CODE_SUCCESS;
}

code_t tsh_update() {
    // called every frame while the module is running. reads what was typed, echoes it
    // and runs the commands, all in task context.
    if (__cli_ready) {
        return cli_reader_update(&__cli_reader);
    }
    return CODE_SUCCESS;
}

code_t tsh_stop() {
    // TODO: called before the module is stopped, used to stop any running processes 
    // but should leave the module in a state where it can be started again
    return CODE_SUCCESS;
}

code_t tsh_dispose() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}