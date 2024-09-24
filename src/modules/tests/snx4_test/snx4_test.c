#include "t3/modules/tests/snx4_test/module.h"
#include "t3/io/gpio.h"
#include "t3/ic/io/snx4.h"
#include "t3/ic/io/snx4165.h"
#include "t3/ic/io/snx4595.h"
#include "t3/rand.h"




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
byte_order_t byte_order = CFG_SYS_BYTE_ORDER;
bit_order_t bit_order = CFG_SYS_BIT_ORDER;

io_pin_t *test_pins[4];
io_pin_t *test_pin1;
io_pin_t *test_pin2;
io_pin_t *test_pin3;
io_pin_t *test_pin4;

static void __init_comm() {
    // TODO: init comm components, messages, etc.
}


code_t snx4_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    __init_comm();

    snx4165_init(&snx4165, SNx4165_MODE_PINS, CHAIN_LEN, (snx4165_config_t) {
        .spi = NULL,
        .pins = {
            .sh_ld = board_claim_pin(sys.board, SNx4_TEST_165_PIN_SH_LD),
            .clk = board_claim_pin(sys.board, SNx4_TEST_165_PIN_CLK),
            .clk_inh = board_claim_pin(sys.board, SNx4_TEST_165_PIN_CLK_INH),
            .qh = board_claim_pin(sys.board, SNx4_TEST_165_PIN_QH),
        }
    });
    snx4165.byte_order = byte_order;
    snx4165.bit_order = bit_order;

    snx4595_init(&snx4595, SNx4595_MODE_PINS, CHAIN_LEN, (snx4595_config_t) {
        .spi = NULL,
        .pins = {
            .rclk = board_claim_pin(sys.board, SNx4_TEST_595_PIN_RCLK),
            .srclk = board_claim_pin(sys.board, SNx4_TEST_595_PIN_SRCLK),
            .ser = board_claim_pin(sys.board, SNx4_TEST_595_PIN_SER),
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

code_t snx4_test_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;
    
    return CODE_UNIMPLEMENTED;
}

code_t snx4_test_start() {
    // TODO: called on first frame when the module should start functioning
    return CODE_SUCCESS;
}

static uint16_t counter = 0;

code_t snx4_test_update() {
    // TODO: called every frame while the module is still running
    static code_t result;
    static len_t claim_cnt = 0;
    static int i, p, c;
    bool write, read;
    
    prev = elapsed_time;
    elapsed_time += sys.clk.elapsed;

    debug("==== FRAME %u ================================", counter);


    //==== IC_TEST ====
    uint16_t w = 0;
    uint16_t r = 0;
    debug("-- IC_TEST --------------------------");
    for (i = 0; i < 10; i++) {
        r = 0;
        w = rand_range(0, 0xFFFF);
        // w = 0xffff;
        snx4595_write(&snx4595, &w, CHAIN_LEN);
    #ifdef SNx4_DEBUG_WRITE
        debug("ic_test[%i]: write:%i (0b|%s)", i,
                w, bin(&w, (PIN_CNT), byte_order, bit_order));
        debug("----------------------------");
    #endif
        result = snx4165_read(&snx4165, &r, CHAIN_LEN);
    #ifdef SNx4_DEBUG_READ
        debug("ic_test[%i]: read:%i (0b|%s)", i,
                r, bin(&r, (PIN_CNT), byte_order, bit_order));
        debug("----------------------------");
    #endif
        if (w != r) {
            error(CODE_TEST_FAIL, "ic_test[%i]: write and read do not match");
        }
        debug("ic_test[%i]: write:%i (0b|%s) / read:%i (0b|%s) == %s", i,
            w, bin(&w, (PIN_CNT), byte_order, bit_order),
            r, bin(&r, (PIN_CNT), byte_order, bit_order),
            w == r ? "PASS" : "FAIL");
        
    }


    //==== PIN_TEST ====
    debug("-- PIN_TEST --------------------------");
    claim_cnt = 0;
    for (i = 0; i < 4; i++) {
        int attempts = 0;
        while (!gpio_ctrl_try_claim_pin(&snx4.gpio, rand_range(0, PIN_CNT), &test_pins[i]) && attempts < 20) {
            sleep_ms(1);
            attempts++;
        }

        if (attempts == 20) {
            error(CODE_CLAIM_FAIL, "failed to claim pin");
            break;
        }
        debug("pin_test: claimed pin %i", test_pins[i]->pin_num);
        claim_cnt++;
    }

    for (i = 0; i < 10; i++) {
        p = rand_range(0, claim_cnt);
        io_pin_t *pin = test_pins[p];
        write = rand_chance(.5);
        pin->value.set(pin, write);
        read = pin->value.get(pin);
        debug("pin_test[%i]: pin[%i] write:%u / read:%u == %s", i, pin->pin_num, write, read, read == write ? "PASS" : "FAIL");

        if (read != write) {
            error(CODE_TEST_FAIL, "pin_test[%i]: pin[%i] write:%u / read:%u == %s", i, pin->pin_num, write, read, read == write ? "PASS" : "FAIL");
        }
    }

    for (int c = 0; c < claim_cnt; c++) {
        if (gpio_ctrl_release_pin(&snx4.gpio, test_pins[c])) {
            debug("pin_test: released pin %i", test_pins[c]->pin_num);
        } else {
            error(CODE_RELEASE_FAIL, "failed to release pin %i", test_pins[c]->pin_num);
        }
    }

    debug("==============================================\n\n");

    sleep_ms(100);

    counter++;
    
    return CODE_SUCCESS;
}

code_t snx4_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}