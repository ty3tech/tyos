#include "t3/modules/spi_loopback/module.h"
#include "t3/io/spi.h"
#include "t3/rand.h"
#include "t3/time.h"


// seconds between test messages. a message also has this long to arrive.
#define TX_RATE 0.5

#define MSG_MIN_SIZE 4
#define MSG_MAX_SIZE 32

// SPI mode 3 on both ends. the master holds CS low for a whole message, and an rp2 slave
// can only receive that way when CPHA is 1 (mode 1 or 3). see the module README.
#define TEST_SPI_POLARITY SERIAL_POLARITY_1
#define TEST_SPI_PHASE SERIAL_PHASE_1

spi_bus_t *spi_tx; // SPI0, the master
spi_bus_t *spi_rx; // SPI1, the slave

spi_master_t __master;

// one link has two ends, and each end has its own object and its own CS pin:
//  __target is the master's view of the peripheral. its CS pin is an output (SPI_MASTER_CS_PIN).
//  __slave is SPI1 itself, running in slave mode. its CS pin is an input (SPI_SLAVE_CS_PIN).
spi_device_t __target_device;
spi_slave_t __target;
spi_slave_t __slave;

char test_data_tx[MSG_MAX_SIZE];
char test_data_rx[MSG_MAX_SIZE];
len_t tx_size;               // size of the message being checked
len_t rx_count;              // bytes of it collected so far
volatile uint32_t rx_events; // IRQ_EVENT_RX events seen for it. written in interrupt context.
ticks_t last_send_time;
int last_send_test;
int last_receive_test;
char *rx_test_name;
bool awaiting_message;   // a message was sent and hasn't been checked yet
uint32_t pass_count;
uint32_t fail_count;

typedef enum {
    TX_TEST_DIRECT,
    TX_TEST_STREAM,
    TX_TEST_WRITE_BYTE ,
    TX_TEST_LAST
} tx_test_t;

typedef enum {
    RX_TEST_DIRECT,
    RX_TEST_STREAM,
    RX_TEST_STREAM_TO_END,
    RX_TEST_LAST
} rx_test_t;


void __send_test_data() {
    // drop anything left from the last message so it can't be counted as part of this one
    ibuf_t discard = { .buf = test_data_rx, .size = sizeof(test_data_rx), .allocd = false, .datatype = DATATYPE_BYTE };
    while (spi_rx->stream.read_to_end(&spi_rx->stream, &discard) > 0) {}

    tx_size = rand_range8(MSG_MIN_SIZE, MSG_MAX_SIZE);
    rand_fill_ascii(test_data_tx, tx_size, false);

    rx_count = 0;
    rx_events = 0;
    awaiting_message = true;
    last_send_time = get_ticks();

    spi_master_set_target(&__master, &__target, false);

    if (last_send_test == TX_TEST_DIRECT) {
        verbose("spi_loopback: SPI0 sending %u bytes using direct write: %.*s", tx_size, tx_size, test_data_tx);

        if_not_try(spi_bus_write(spi_tx, test_data_tx, tx_size)) {
            error(_os_code, "spi_loopback: failed to send test data");
        }
    } else if (last_send_test == TX_TEST_STREAM) {
        verbose("spi_loopback: SPI0 sending %u bytes using stream: %.*s", tx_size, tx_size, test_data_tx);

        if_not_try(stream_write(&spi_tx->stream, test_data_tx, tx_size)) {
            error(_os_code, "spi_loopback: failed to send test data");
        }
    } else if (last_send_test == TX_TEST_WRITE_BYTE) {
        verbose("spi_loopback: SPI0 sending %u bytes using write_byte: %.*s", tx_size, tx_size, test_data_tx);

        for (len_t i = 0; i < tx_size; i++) {
            if_not_try(spi_bus_write_byte(spi_tx, test_data_tx[i])) {
                error(_os_code, "spi_loopback: failed to send test data");
            }
        }
    }

    spi_master_clear_target(&__master);
    
    last_send_test++;
    if (last_send_test >= TX_TEST_LAST) {
        last_send_test = 0;
    }

}

// runs in interrupt context, one or more times per message. by now the port has moved
// the bytes into SPI1's rx buffer, so this only counts the event.
void __on_spi1_rx(event_args_t *eargs) {
    rx_events++;
}

// appends whatever SPI1 has received to test_data_rx. only called from the update loop,
// so nothing else writes rx_count or test_data_rx while it runs.
static void __collect_rx() {
    rx_test_name = last_receive_test == RX_TEST_DIRECT ? "direct read" : last_receive_test == RX_TEST_STREAM ? "stream" : "stream to end";

    if (rx_count < sizeof(test_data_rx)) {
        ibuf_t dest = { .buf = test_data_rx + rx_count, .size = sizeof(test_data_rx) - rx_count, .allocd = false, .datatype = DATATYPE_BYTE };

        if (last_receive_test == RX_TEST_DIRECT) {
            // the direct call. it returns what has arrived and doesn't wait, because
            // spi_loopback_init set SPI1's read_behavior to STREAM_BEHAVIOR_AVAILABLE.
            int result = spi_bus_read(spi_rx, dest.buf, dest.size);

            if (result > 0) {
                rx_count += result;
            } else if (result < 0) {
                error(result, "spi_loopback: failed to direct read from SPI1");
            }
        } else if (last_receive_test == RX_TEST_STREAM) {
            int result = stream_read(&spi_rx->stream, dest.buf, dest.size);

            if (result > 0) {
                rx_count += result;
            } else if (result < 0) {
                error(result, "spi_loopback: failed to stream read from SPI1 stream");
            }
        } else if (last_receive_test == RX_TEST_STREAM_TO_END) {
            int result = stream_read_to_end(&spi_rx->stream, &dest);

            if (result > 0) {
                rx_count += result;
            } else if (result < 0) {
                error(result, "spi_loopback: failed to stream read_to_end from SPI1 stream");
            }
        }
    }
}


code_t spi_loopback_init(module_t *self, module_reg_t *reg) {
    verbose("spi_loopback_init: initializing SPI loopback");

    serial_config_t config;
    spi_default_config(&config);
    config.polarity = TEST_SPI_POLARITY;
    config.phase = TEST_SPI_PHASE;

    spi_tx = board_get_spi(&BOARD_LOCAL, 0);
    spi_rx = board_get_spi(&BOARD_LOCAL, 1);
    validate_not_null(spi_tx, spi_rx);

    io_pin_t *master_cs = board_get_pin(&BOARD_LOCAL, SPI_MASTER_CS_PIN, PIN_NUM_SCHEME_GPIO);
    io_pin_t *slave_cs = board_get_pin(&BOARD_LOCAL, SPI_SLAVE_CS_PIN, PIN_NUM_SCHEME_GPIO);
    validate_not_null(master_cs, slave_cs);

    // the order below keeps the shared lines quiet while both ends come up.

    // 1. the slave's CS pin becomes an input, so it can't fight the master's CS output
    try_fail(spi_slave_init(&__slave, spi_rx, &spi_rx->local_device, slave_cs, IO_PIN_ACTIVE_LOW, SPI_SLAVE_FLAG_NONE, "loopback_rx", &config));

    // 2. the master, and its view of the peripheral. this drives CS high (deselected).
    try_fail(spi_master_init(&__master, spi_tx, SPI_MASTER_FLAG_NONE, "loopback_tx"));
    try_fail(spi_device_init(&__target_device, spi_tx));
    try_fail(spi_slave_init(&__target, spi_tx, &__target_device, master_cs, IO_PIN_ACTIVE_LOW, SPI_SLAVE_FLAG_AUTO_SELECT, "loopback_target", &config));
    try_fail(spi_bus_activate_default(spi_tx));
    try_fail(spi_master_add_slave(&__master, &__target));
    verbose("spi_loopback_init: SPI master initialized");

    // 3. the slave starts listening. it isn't selected yet.
    try_fail(spi_bus_activate_default(spi_rx));
    try_fail(event_manager_subscribe(&spi_rx->irq->events, &IRQ_EVENT_RX, __on_spi1_rx, NULL));

    // the update loop polls SPI1 without knowing how much of a message has arrived, so
    // a read must return what is there and never wait. this is the bus stream's config,
    // and it applies to spi_bus_read as well as to the stream.
    spi_rx->stream.cfg.read_behavior = STREAM_BEHAVIOR_AVAILABLE;
    verbose("spi_loopback_init: SPI slave initialized");

    // 4. the master switches to the target's SPI mode. CS stays inactive here: each
    //    stream_write asserts it for the length of one message and then releases it.
    try_fail(spi_master_set_target(&__master, &__target, false));

    return CODE_SUCCESS;
}

code_t spi_loopback_get_streams(module_t *self, stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;

    return CODE_UNIMPLEMENTED;
}

code_t spi_loopback_start(module_t *self) {
    // TODO: called on first frame when the module should start functioning
    info("spi_loopback: starting. SPI0 (master) sends a random message to SPI1 (slave) twice a second");
    __send_test_data();
    return CODE_SUCCESS;
}

code_t spi_loopback_enable(module_t *self, bool enabled) {
    // TODO: called when the system is suspending or resuming the module
    // this is a good place to enable or disable any hardware components
    // or other resources that are not needed when the module is not running
    // this is also a good place to start or stop any threads that are not needed
    // when the module is not running
    return CODE_SUCCESS;
}

code_t spi_loopback_update(module_t *self) {
    bool rate_elapsed = time_elapsed(last_send_time, get_ticks(), TIME_PREC_TICKS, TIME_PREC_S) > TX_RATE;

    if (awaiting_message) {
        // collect what has arrived so far. the last few bytes of a message can still be
        // in the hardware FIFO at this point (their interrupt comes about 280us after
        // the last byte at this baud rate). read_to_end picks those up as well, which
        // is normal. the interrupt check is below, once the whole message is in.
        __collect_rx();
    } else {
        // the last message has been checked, send the next one when it's due
        if (rate_elapsed) {
            __send_test_data();
        }
        return CODE_SUCCESS;
    }

    len_t received = rx_count;
    bool rx_finished = false;

    if (received > 0 && rx_events == 0 && (received >= tx_size || rate_elapsed)) {
        // every message is at least MSG_MIN_SIZE (4) bytes, which is enough to raise the
        // receive interrupt while the master is still sending. so no event means the
        // bytes only arrived because the update loop polled for them.
        warn("spi_loopback: received %u bytes by polling, but SPI1 raised no IRQ_EVENT_RX", received);
    }

    if (received >= tx_size) {
        
        if (received == tx_size && memcmp(test_data_tx, test_data_rx, tx_size) == 0) {
            pass_count++;
            info("spi_loopback: PASS, %u bytes using %s (%u passed, %u failed)", tx_size, rx_test_name, pass_count, fail_count);
        } else {
            fail_count++;
            error(CODE_VALIDATION_FAILURE, "spi_loopback: FAIL, data mismatch using %s. sent %u bytes: %.*s, received %u bytes: %.*s (%u passed, %u failed)",
                rx_test_name, tx_size, tx_size, test_data_tx, received, received, test_data_rx, pass_count, fail_count);
        }
        awaiting_message = false;
        rx_finished = true;
    } else if (rate_elapsed) {
        fail_count++;
        error(CODE_TIMEOUT, "spi_loopback: FAIL, received %u of %u bytes before the timeout using %s (%u passed, %u failed)",
            received, tx_size, rx_test_name, pass_count, fail_count);
        awaiting_message = false;
        rx_finished = true;
    }

    if (rx_finished) {
        last_receive_test++;
        if (last_receive_test >= RX_TEST_LAST) {
            last_receive_test = 0;
        }
    }

    return CODE_SUCCESS;
}

code_t spi_loopback_stop(module_t *self) {
    // TODO: called before the module is stopped, used to stop any running processes
    // but should leave the module in a state where it can be started again
    return CODE_SUCCESS;
}

code_t spi_loopback_dispose(module_t *self) {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}
