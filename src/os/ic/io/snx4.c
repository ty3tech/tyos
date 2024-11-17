#include "t3/ic/io/snx4.h"
#include "t3/math.h"
#include "t3/io/board.h"
#include "t3/io/gpio.h"
#include "t3/ic/io/snx4165.h"
#include "t3/ic/io/snx4595.h"

#if OS_CAPS(IC_SNx4)


snx4_gpio_t *snx4_gpio_create(gpio_ctrl_t *self, struct __snx4165 *snx4165, struct __snx4595 *snx4595, io_pin_t *pins) {
    snx4_gpio_t *snx4 = mem->alloc0(sizeof(snx4_gpio_t));
    snx4->snx4165 = snx4165;
    snx4->snx4595 = snx4595;
    snx4_gpio_init(snx4, pins);
    return snx4;
}

code_t snx4_gpio_init(snx4_gpio_t *snx4, io_pin_t *pins) {
    inst_num_t pin_cnt = maxu16(
        snx4->snx4165 == NULL ? 0 : snx4->snx4165->chain_length, 
        snx4->snx4595 == NULL ? 0 : snx4->snx4595->chain_length) * SNx4_PIN_CNT;

    if (pin_cnt == 0) {
        return CODE_INVALID_ARGS;
    }

    snx4->gpio.parent = snx4;
    snx4->gpio.board = BOARD_INST;

    gpio_ctrl_init(&snx4->gpio, pin_cnt, pins);

    if (snx4->snx4165 != NULL) {
        snx4->snx4165->snx4 = snx4;
    }
    if (snx4->snx4595 != NULL) {
        snx4->snx4595->snx4 = snx4;
    }

    for (int i = 0; i < pin_cnt; i++) {
        pins[i].gpio = &snx4->gpio;
        snx4_pin_init(&pins[i], i, false);
        if (i < snx4->snx4165->chain_length * SNx4_PIN_CNT) {
            snx4165_pin_init(snx4->snx4165, &pins[i], i, false);
        }
        if (i < snx4->snx4595->chain_length * SNx4_PIN_CNT) {
            snx4595_pin_init(snx4->snx4595, &pins[i], i, false);
        }
    }

    return CODE_SUCCESS;
}

io_dir_t __snx4_pin_get_dir(io_pin_t *pin) {
    return IO_DIR_ANY;
}

void __snx4_pin_set_dir(io_pin_t *pin, io_dir_t dir) {
    // don't need to do anything, get/set functions are already hooked up accordingly
}

io_pin_function_t __snx4_pin_get_func(io_pin_t *pin) {
    return IO_PIN_FUNC_GPIO;
}

void __snx4_pin_set_func(io_pin_t *pin, io_pin_function_t func) {
    error(CODE_INVALID_ACTION, "snx4165 pin %i is read only and only usable as GPIO", pin->pin_num);
}

io_pull_t __snx4_pin_get_pull(io_pin_t *pin) {
    return IO_PULL_NONE;
}

void __snx4_pin_set_pull(io_pin_t *pin, io_pull_t pull) {
    error(CODE_INVALID_ACTION, "snx4 pins %i have no pull resistors", pin->pin_num);
}

io_drive_t __snx4_pin_get_drive(io_pin_t *pin) {
    return IO_DRIVE_DEFAULT;
}

void __snx4_pin_set_drive(io_pin_t *pin, io_drive_t drive) {
    error(CODE_INVALID_ACTION, "snx4165 pin %i is read only", pin->pin_num);
}


code_t snx4_pin_init(io_pin_t *pin, pin_number_t pin_num, bool active_high) {
    pin->pin_num = pin_num;
    pin->active_high = active_high;
    // PROPS
    pin->value.get = NULL;
    pin->value.set = NULL;
    pin->dir.get = __snx4_pin_get_dir;
    pin->dir.set = __snx4_pin_set_dir;
    pin->func.get = __snx4_pin_get_func;
    pin->func.set = __snx4_pin_set_func;
    pin->pull.get = __snx4_pin_get_pull;
    pin->pull.set = __snx4_pin_set_pull;
    pin->drive.get = __snx4_pin_get_drive;
    pin->drive.set = __snx4_pin_set_drive;
    pin->is_active.get = io_pin_get_active;
    pin->is_active.set = io_pin_set_active;
    
    return CODE_SUCCESS;
}

#endif