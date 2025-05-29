#include "t3/modules/tests/snx4_test/module.h"
#include "t3/io/gpio.h"
#include "t3/ic/io/snx4.h"
#include "t3/ic/io/snx4165.h"
#include "t3/ic/io/snx4595.h"
#include "t3/rand.h"
#include "t3/rp2/snx4165.h"




/* 
    test module for the SNx4165 and SNx4595 shift registers
    this module will write a counter to the SNx4595 and read it back from the SNx4165
    the counter will be incremented every frame
    supports chaining both devices but they must be chained equally
*/


#define CHAIN_LEN 2
#define PIN_CNT (CHAIN_LEN * SNx4_PIN_CNT)
#define SNx4165_PIO_DRIVER 1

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

snx4165_pio_interface_t snx4165_pio_interface;
snx4165_gpio_interface_t snx4165_gpio_interface;
snx4165_interfaces_t snx4165_interfaces;
snx4595_gpio_interface_t snx4595_gpio_interface;
snx4595_interfaces_t snx4595_interfaces;

static void __init_comm() {
    // TODO: init comm components, messages, etc.
}


code_t snx4_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    __init_comm();

#if SNx4165_PIO_DRIVER
    snx4165_pio_interface_config_t cfg = SNx4165_PIO_INTERFACE_CONFIG();
    cfg.interfaces = &snx4165_interfaces;
    cfg.chain_len = CHAIN_LEN;
    cfg.base_pin = board_claim_pin(sys.board, SNx4_TEST_165_PIN_SH_LD, PIN_NUM_SCHEME_GPIO);
    cfg.read_mask = 0b100;
    cfg.pulse_mask = 0b010;
    cfg.shift_mask = 0b001;
    cfg.snx4165 = &snx4165;
    snx4165_pio_interface_init(&snx4165_pio_interface, &cfg);

    snx4165_config_t snx4165_config = SNx4165_CONFIG();
    snx4165_config.chain_len = CHAIN_LEN;
    snx4165_init(&snx4165, &snx4165_interfaces, &snx4165_config);
#else
    snx4165_gpio_interface_init(&snx4165_gpio_interface, &snx4165_interfaces,
        board_claim_pin(sys.board, SNx4_TEST_165_PIN_CLK, PIN_NUM_SCHEME_GPIO),
        board_claim_pin(sys.board, SNx4_TEST_165_PIN_SH_LD, PIN_NUM_SCHEME_GPIO),
        board_claim_pin(sys.board, SNx4_TEST_165_PIN_QH, PIN_NUM_SCHEME_GPIO),
        board_claim_pin(sys.board, SNx4_TEST_165_PIN_CLK_INH, PIN_NUM_SCHEME_GPIO)
    );
    snx4165_config_t snx4165_config = SNx4165_CONFIG();
    snx4165_config.chain_len = CHAIN_LEN;
    // snx4165_config.byte_order = byte_order;
    // snx4165_config.bit_order = bit_order;
    snx4165_config.invert_output = false;
    snx4165_init(&snx4165, &snx4165_interfaces, &snx4165_config);
#endif

    snx4595_gpio_interface_init(&snx4595_gpio_interface, &snx4595_interfaces,
        board_claim_pin(sys.board, SNx4_TEST_595_PIN_SER, PIN_NUM_SCHEME_GPIO),
        board_claim_pin(sys.board, SNx4_TEST_595_PIN_RCLK, PIN_NUM_SCHEME_GPIO),
        board_claim_pin(sys.board, SNx4_TEST_595_PIN_SRCLK, PIN_NUM_SCHEME_GPIO),
        NULL,
        NULL
    );
    snx4595_config_t snx4595_config = SNx4595_CONFIG();
    snx4595_config.chain_len = CHAIN_LEN;
    // snx4595_config.byte_order = byte_order;
    // snx4595_config.bit_order = bit_order;
    snx4595_init(&snx4595, &snx4595_interfaces, &snx4595_config);

    snx4_gpio_init(&snx4, &snx4165, &snx4595, snx4_pins);

    test_pin1 = gpio_ctrl_claim_pin(&snx4.gpio, 1, PIN_NUM_SCHEME_GPIO);
    test_pin2 = gpio_ctrl_claim_pin(&snx4.gpio, 4, PIN_NUM_SCHEME_GPIO);
    test_pin3 = gpio_ctrl_claim_pin(&snx4.gpio, 9, PIN_NUM_SCHEME_GPIO);
    test_pin4 = gpio_ctrl_claim_pin(&snx4.gpio, 13, PIN_NUM_SCHEME_GPIO);
    
    debug("snx4_test: starting test with byte_order: "__STRINGIFY(SYS_CFG(BYTE_ORDER))", bit_order: "__STRINGIFY(SYS_CFG(BIT_ORDER)));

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

static code_t __run_read_only_test() {
    static code_t result;
    uint16_t r = 0;
    uint32_t i = 1;
    
    while (i > 0) {
        r = 0;
        
        result = snx4165_read(&snx4165, &r, CHAIN_LEN);
        if (r < 0xffff) {
            info("ic_test[%i]: INPUT DETECTED", i);
        }
        debug("ic_test[%i]: read:%i (0b|%s)", i,
                r, bin(&r, (PIN_CNT), byte_order, bit_order));
        
        sleep_ms(100);
        i++;
    }

    return result;
}

static code_t __run_pio_test() {
    // return snx4165_pio_interface_read(&snx4165_pio_interface);
    return CODE_SUCCESS;
}

code_t snx4_test_update() {
    // TODO: called every frame while the module is still running
    return __run_pio_test();
    
    static code_t result;
    static len_t claim_cnt = 0;
    static int i, p, c;
    bool write, read;
    
    prev = elapsed_time;
    elapsed_time += sys.clk.elapsed;

    return CODE_SUCCESS;


    debug("==== FRAME %u ================================", counter);


    //==== IC_TEST ====
    uint16_t w = 0;
    uint16_t r = 0;
    debug("-- IC_TEST --------------------------");
    for (i = 0; i < 10; i++) {
        r = 0;
        w = rand_len(0, 0xFFFF);
        // w = 0xffff;
        snx4595_write(&snx4595, &w, CHAIN_LEN);
    #ifdef SNx4_DEBUG_WRITE
        debug("ic_test[%i]: write:%i (0b|%s)", i,
                w, bin(&w, (PIN_CNT), byte_order, bit_order));
        // debug("----------------------------");
    #endif
        result = snx4165_read(&snx4165, &r, CHAIN_LEN);
    #ifdef SNx4_DEBUG_READ
        debug("ic_test[%i]: read:%i (0b|%s)", i,
                r, bin(&r, (PIN_CNT), byte_order, bit_order));
        // debug("----------------------------");
    #endif
        if (w != r) {
            error(CODE_TEST_FAIL, "ic_test[%i]: write and read do not match", i);
        }
        debug("ic_test[%i]: write:%i (0b|%s) / read:%i (0b|%s) == %s", i,
            w, bin(&w, (PIN_CNT), byte_order, bit_order),
            r, bin(&r, (PIN_CNT), byte_order, bit_order),
            w == r ? "PASS" : "FAIL");
        debug("----------------------------");
        
        sleep_ms(500);
    }


    //==== PIN_TEST ====
    debug("-- PIN_TEST --------------------------");
    claim_cnt = 0;
    for (i = 0; i < 4; i++) {
        int attempts = 0;
        while (!gpio_ctrl_try_claim_pin(&snx4.gpio, rand_len(0, PIN_CNT), PIN_NUM_SCHEME_GPIO, &test_pins[i]) && attempts < 20) {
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
        p = rand_len(0, claim_cnt);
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