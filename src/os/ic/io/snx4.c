#include "t3/ic/io/snx4.h"
#include "t3/math.h"
#include "t3/io/board.h"
#include "t3/io/gpio.h"
#include "t3/ic/io/snx4165.h"
#include "t3/ic/io/snx4595.h"

#if OS_CAPS(IC_SNx4)


#if OS_CAPS_AND(IC_SNx4165, IC_SNx4595)
snx4_gpio_t *snx4_gpio_create(struct __snx4165 *snx4165, struct __snx4595 *snx4595, io_pin_t *pins) {
    snx4_gpio_t *snx4 = mem->alloc0(sizeof(snx4_gpio_t));
    snx4->snx4165 = snx4165;
    snx4->snx4595 = snx4595;
    snx4_gpio_init(snx4, snx4165, snx4595, pins);
    return snx4;
}
#elif OS_CAPS(IC_SNx4595)
snx4_gpio_t *snx4_gpio_create(struct __snx4595 *snx4595, io_pin_t *pins) {
    snx4_gpio_t *snx4 = mem->alloc0(sizeof(snx4_gpio_t));
    snx4->snx4595 = snx4595;
    snx4_gpio_init(snx4, snx4595, pins);
    return snx4;
}
#elif OS_CAPS(IC_SNx4165)
snx4_gpio_t *snx4_gpio_create(struct __snx4165 *snx4165, io_pin_t *pins) {
    snx4_gpio_t *snx4 = mem->alloc0(sizeof(snx4_gpio_t));
    snx4->snx4165 = snx4165;
    snx4_gpio_init(snx4, snx4165, pins);
    return snx4;
}
#endif

#if OS_CAPS_AND(IC_SNx4165, IC_SNx4595)
code_t snx4_gpio_init(snx4_gpio_t *snx4, struct __snx4165 *snx4165, struct __snx4595 *snx4595, io_pin_t *pins) {
    snx4->snx4595 = snx4595;
    snx4->snx4165 = __snx4165;
    inst_num_t pin_cnt = maxu16(
        snx4->snx4165 == NULL ? 0 : snx4->snx4165->chain_length, 
        snx4->snx4595 == NULL ? 0 : snx4->snx4595->chain_length) * SNx4_PIN_CNT;
#elif OS_CAPS(IC_SNx4595)
code_t snx4_gpio_init(snx4_gpio_t *snx4, struct __snx4595 *snx4595, io_pin_t *pins) {
    snx4->snx4595 = snx4595;
    inst_num_t pin_cnt = snx4->snx4595 == NULL ? 0 : snx4->snx4595->chain_length * SNx4_PIN_CNT;
#elif OS_CAPS(IC_SNx4165)
code_t snx4_gpio_init(snx4_gpio_t *snx4, struct __snx4165 *snx4165, io_pin_t *pins) {
    snx4->snx4165 = __snx4165;
    inst_num_t pin_cnt = snx4->snx4165 == NULL ? 0 : snx4->snx4165->chain_length * SNx4_PIN_CNT;
#else
    #error "SNx4 requires at least one shift register to be initialized"
#endif

    if (pin_cnt == 0) {
        return CODE_INVALID_ARGS;
    }

    snx4->gpio.parent = snx4;
    snx4->gpio.board = BOARD_LOCAL;

    gpio_ctrl_init(&snx4->gpio, pin_cnt, pins);

#if OS_CAPS(IC_SNx4165)
    if (snx4->snx4165 != NULL) {
        snx4->snx4165->snx4 = snx4;
    }
#endif
#if OS_CAPS(IC_SNx4595)
    if (snx4->snx4595 != NULL) {
        snx4->snx4595->snx4 = snx4;
    }
#endif

    for (int i = 0; i < pin_cnt; i++) {
        snx4->gpio.pins[i].gpio = &snx4->gpio;
        snx4_pin_init(&snx4->gpio.pins[i], i, false);
#if OS_CAPS(IC_SNx4165)
        if (i < snx4->snx4165->chain_length * SNx4_PIN_CNT) {
            snx4165_pin_init(snx4->snx4165, &snx4->gpio.pins[i], i, false);
        }
#endif
#if OS_CAPS(IC_SNx4595)
        if (i < snx4->snx4595->chain_length * SNx4_PIN_CNT) {
            snx4595_pin_init(snx4->snx4595, &snx4->gpio.pins[i], i, false);
        }
#endif
    }

    return CODE_SUCCESS;
}

io_dir_t __snx4_pin_get_dir(io_pin_t *pin) {
    if (pin->gpio == NULL || pin->gpio->parent == NULL) {
        error(CODE_NULL_REF, "pin->gpio or pin->gpio->parent is NULL");
        return IO_DIR_ANY;
    }
    
    snx4_gpio_t *snx4 = (snx4_gpio_t *)pin->gpio->parent;
#if OS_CAPS_AND(IC_SNx4165, IC_SNx4595)
    if (snx4->snx4165 != NULL && snx4->snx4595 != NULL) {
        return IO_DIR_ANY;
    }
#endif
#if OS_CAPS(IC_SNx4165)
    if (snx4->snx4165 != NULL) {
        return IO_DIR_IN;
    }
#endif
#if OS_CAPS(IC_SNx4595)
    if (snx4->snx4595 != NULL) {
        return IO_DIR_OUT;
    }
#endif

    error(CODE_INVALID_STATE, "snx4 has no shift register");
    return IO_DIR_ANY;
}

void __snx4_pin_set_dir(io_pin_t *pin, io_dir_t dir) {
    // shouldn't need to do anything, get/set functions are already hooked up accordingly
    if (pin->gpio == NULL || pin->gpio->parent == NULL) {
        error(CODE_NULL_REF, "pin->gpio or pin->gpio->parent is NULL");
        return;
    }
    
    snx4_gpio_t *snx4 = (snx4_gpio_t *)pin->gpio->parent;
#if OS_CAPS_AND(IC_SNx4165, IC_SNx4595)
    if (snx4->snx4165 != NULL && snx4->snx4595 != NULL) {
        return;
    }
#endif
#if OS_CAPS(IC_SNx4165)
    if (snx4->snx4165 != NULL) {
        if (dir != IO_DIR_IN) {
            error(CODE_INVALID_ACTION, "snx4165 pin %i is read only and only usable as GPIO", pin->pin_num);
        } else {
            return;
        }
    }
#endif
#if OS_CAPS(IC_SNx4595)
    if (snx4->snx4595 != NULL) {
        if (dir != IO_DIR_OUT) {
            error(CODE_INVALID_ACTION, "snx4595 pin %i is write only and only usable as GPIO", pin->pin_num);
        } else{
            return;
        }
    }
#endif

    error(CODE_INVALID_STATE, "snx4 has no shift register");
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
