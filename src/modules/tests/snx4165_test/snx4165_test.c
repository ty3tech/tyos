#include "t3/modules/tests/snx4165_test/module.h"
#include "t3/io/gpio.h"
#include "t3/ic/io/snx4.h"
#include "t3/ic/io/snx4165.h"
#include "t3/ic/io/snx4595.h"





/* 
    test module for the SNx4165 and SNx4595 shift registers
    this module will write a counter to the SNx4595 and read it back from the SNx4165
    the counter will be incremented every frame
    supports chaining both devices but they must be chained equally
*/


#define CHAIN_LEN 2
#define PIN_CNT (CHAIN_LEN * SNx4_PIN_CNT)

snx4165_t snx4165;
snx4595_t snx4595;
snx4_gpio_t snx4;
io_pin_t snx4_pins[CHAIN_LEN * SNx4_PIN_CNT];
time_base_t elapsed_time = 0;
time_base_t prev = 0;
byte_order_t byte_order = BYTE_ORDER_MSB;
bit_order_t bit_order = BIT_ORDER_MSB;

io_pin_t *test_pin1;
io_pin_t *test_pin2;
io_pin_t *test_pin3;
io_pin_t *test_pin4;

static void __init_comm() {
    // TODO: init comm components, messages, etc.
}


code_t snx4165_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    __init_comm();

    snx4165_init(&snx4165, SNx4165_MODE_PINS, CHAIN_LEN, (snx4165_config_t) {
        .spi = NULL,
        .pins = {
            .sh_ld = board_claim_pin(sys.board, 14),
            .clk = board_claim_pin(sys.board, 15),
            .clk_inh = board_claim_pin(sys.board, 12),
            .qh = board_claim_pin(sys.board, 13),
        }
    });
    snx4165.byte_order = byte_order;
    snx4165.bit_order = bit_order;

    snx4595_init(&snx4595, SNx4595_MODE_PINS, CHAIN_LEN, (snx4595_config_t) {
        .spi = NULL,
        .pins = {
            .rclk = board_claim_pin(sys.board, 26),
            .srclk = board_claim_pin(sys.board, 27),
            .ser = board_claim_pin(sys.board, 2),
        }
    });
    snx4595.byte_order = byte_order;
    snx4595.bit_order = bit_order;

    debug("snx4_test: starting test with byte_order: "__STRINGIFY(SYS_CFG(BYTE_ORDER))", bit_order: "__STRINGIFY(SYS_CFG(BIT_ORDER)));
    
    snx4.snx4165 = &snx4165;
    snx4.snx4595 = &snx4595;

    snx4_gpio_init(&snx4, snx4_pins);

    test_pin1 = gpio_ctrl_claim_pin(&snx4.gpio, 1);
    test_pin2 = gpio_ctrl_claim_pin(&snx4.gpio, 4);
    test_pin3 = gpio_ctrl_claim_pin(&snx4.gpio, 9);
    test_pin4 = gpio_ctrl_claim_pin(&snx4.gpio, 13);
    
    return CODE_SUCCESS;
}

code_t snx4165_test_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;
    
    return CODE_UNIMPLEMENTED;
}

code_t snx4165_test_start() {
    // TODO: called on first frame when the module should start functioning
    return CODE_SUCCESS;
}

static byte_t b[2] = {0};
static uint16_t counter = 0;

code_t snx4165_test_update() {
    // TODO: called every frame while the module is still running
    static code_t result;
    
    prev = elapsed_time;
    elapsed_time += sys.clk.elapsed;

    debug("==== FRAME %u ================================", counter);
    snx4595_write(&snx4595, (byte_t *)&counter, CHAIN_LEN);
#ifdef SNx4_DEBUG_WRITE
    debug("----------------------------");
#endif
    result = snx4165_read(&snx4165, b, CHAIN_LEN);
#ifdef SNx4_DEBUG_READ
    debug("----------------------------");
#endif

    debug("write[%i] / read[%i]: 0b|%s", counter, *(uint16_t*)b, 
        bin(b, (PIN_CNT), byte_order, bit_order));

    debug("test_pins: [%i:%i, %i:%i, %i:%i, %i:%i]", 
        test_pin1->pin_num, test_pin1->value.get(test_pin1),
        test_pin2->pin_num, test_pin2->value.get(test_pin2),
        test_pin3->pin_num, test_pin3->value.get(test_pin3),
        test_pin4->pin_num, test_pin4->value.get(test_pin4));

    debug("\n\n");

    sleep_ms(10);

    counter++;
    
    return CODE_SUCCESS;
}

code_t snx4165_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}