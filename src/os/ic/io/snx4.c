#include "t3/ic/io/snx4.h"
#include "t3/math.h"
#include "t3/io/board.h"
#include "t3/io/gpio.h"
#include "t3/ic/io/snx4165.h"
#include "t3/ic/io/snx4595.h"

#if OS_CAPS_OR(IC_SNx4165, IC_SNx4595)


#if OS_CAPS_AND(IC_SNx4165, IC_SNx4595)
snx4_gpio_t *snx4_gpio_create(struct __snx4165 *snx4165, struct __snx4595 *snx4595, io_pin_t *pins) {
    snx4_gpio_t *snx4 = mem->alloc0(sizeof(snx4_gpio_t));

    if (snx4 == NULL) {
        error(CODE_ALLOC_FAIL, "failed to alloc snx4_gpio_t");
        return NULL;
    }
    if (snx4_gpio_init(snx4, snx4165, snx4595, pins) < CODE_SUCCESS) {
        mem->free(snx4);
        error(_os_code, "failed to init snx4_gpio_t");
        return NULL;
    }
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
code_t snx4_gpio_init(snx4_gpio_t *snx4, struct __snx4165 *snx4165, 
    struct __snx4595 *snx4595, io_pin_t *pins) {
    snx4->snx4595 = snx4595;
    snx4->snx4165 = snx4165;
    inst_num_t pin_cnt = maxu16(
        snx4->snx4165 == NULL ? 0 : snx4->snx4165->chain_len, 
        snx4->snx4595 == NULL ? 0 : snx4->snx4595->chain_len) * SNx4_PIN_CNT;
#elif OS_CAPS(IC_SNx4595)
code_t snx4_gpio_init(snx4_gpio_t *snx4, struct __snx4595 *snx4595, io_pin_t *pins) {
    snx4->snx4595 = snx4595;
    inst_num_t pin_cnt = snx4->snx4595 == NULL ? 0 : snx4->snx4595->chain_len * SNx4_PIN_CNT;
#elif OS_CAPS(IC_SNx4165)
code_t snx4_gpio_init(snx4_gpio_t *snx4, struct __snx4165 *snx4165, io_pin_t *pins) {
    snx4->snx4165 = __snx4165;
    inst_num_t pin_cnt = snx4->snx4165 == NULL ? 0 : snx4->snx4165->chain_len * SNx4_PIN_CNT;
#else
    #error "SNx4 requires at least one shift register to be initialized"
#endif

    if (pin_cnt == 0) {
        return CODE_INVALID_ARGS;
    }

    snx4->gpio.parent = snx4;
    snx4->gpio.board = &BOARD_LOCAL;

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
        snx4_pin_init(snx4, &snx4->gpio.pins[i], i, false);
        snx4->gpio.pins[i].gpio = &snx4->gpio;
#if OS_CAPS(IC_SNx4165)
        if (snx4->snx4165 != NULL && i < snx4->snx4165->chain_len * SNx4_PIN_CNT) {
            snx4165_pin_init(snx4->snx4165, &snx4->gpio.pins[i], i, false);
        }
#endif
#if OS_CAPS(IC_SNx4595)
        if (snx4->snx4595 != NULL && i < snx4->snx4595->chain_len * SNx4_PIN_CNT) {
            snx4595_pin_init(snx4->snx4595, &snx4->gpio.pins[i], i, false);
        }
#endif
    }

    return CODE_SUCCESS;
}

#if OS_CAPS(IC_SNx4595)
code_t snx4_gpio_set_595(snx4_gpio_t *self, struct __snx4595 *snx4595) {
    validate(self != NULL);
    validate(snx4595 != NULL);

    if (self->snx4595 != NULL) {
        // TODO: disconnect existing 595 from gpio ctrl
        self->snx4595->snx4 = NULL;
    }

    self->snx4595 = snx4595;
    for (inst_num_t i = 0; i < self->gpio.pin_cnt; i++) {
        snx4595_pin_init(snx4595, &self->gpio.pins[i], i, true);
    }
    return CODE_SUCCESS;
}
#endif

#if OS_CAPS(IC_SNx4165)
code_t snx4_gpio_set_165(snx4_gpio_t *self, struct __snx4165 *snx4165) {
    validate(self != NULL);
    validate(snx4165 != NULL);

    if (self->snx4165 != NULL) {
        // TODO: disconnect existing 595 from gpio ctrl
        self->snx4165->snx4 = NULL;
    }

    self->snx4165 = snx4165;
    for (inst_num_t i = 0; i < self->gpio.pin_cnt; i++) {
        snx4165_pin_init(snx4165, &self->gpio.pins[i], i, true);
    }
    return CODE_SUCCESS;
}
#endif

static io_dir_t __snx4_pin_get_dir(io_pin_t *pin) {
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

static void __snx4_pin_set_dir(io_pin_t *pin, io_dir_t dir) {
    // shouldn't need to do anything, get/set functions are already hooked up accordingly
    if (pin->gpio == NULL || pin->gpio->parent == NULL) {
        error(CODE_NULL_REF, "pin->gpio or pin->gpio->parent is NULL");
        return;
    }
    
    snx4_gpio_t *snx4 = (snx4_gpio_t *)pin->gpio->parent;
#if OS_CAPS_AND(IC_SNx4165, IC_SNx4595)
    if (snx4->snx4165 != NULL && snx4->snx4595 != NULL) {
        // can be set either direction if both shift registers are present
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

static io_pin_function_t __snx4_pin_get_func(io_pin_t *pin) {
    return IO_PIN_FUNC_GPIO;
}

static void __snx4_pin_set_func(io_pin_t *pin, io_pin_function_t func) {
    error(CODE_INVALID_ACTION, "snx4165 pin %i is read only and only usable as GPIO", pin->pin_num);
}

static io_pull_t __snx4_pin_get_pull(io_pin_t *pin) {
    return IO_PULL_NONE;
}

static void __snx4_pin_set_pull(io_pin_t *pin, io_pull_t pull) {
    error(CODE_INVALID_ACTION, "snx4 pins %i have no pull resistors", pin->pin_num);
}

static io_drive_t __snx4_pin_get_drive(io_pin_t *pin) {
    return IO_DRIVE_DEFAULT;
}

static void __snx4_pin_set_drive(io_pin_t *pin, io_drive_t drive) {
    error(CODE_INVALID_ACTION, "snx4165 pin %i is read only", pin->pin_num);
}

static void __snx4_pin_dispose(io_pin_t *pin) {
    if (pin == NULL) return;

    if (pin->gpio == NULL || pin->gpio->parent == NULL) {
        error(CODE_NULL_REF, "pin->gpio is NULL");
        return;
    }

    // TODO: any cleanup needed for snx4_gpio_t?
    // or do we only dispose when the snx4_gpio_t is disposed?
}

code_t snx4_pin_init(snx4_gpio_t *snx4, io_pin_t *pin, pin_number_t pin_num, bool active_high) {
    io_pin_config_t cfg = IO_PIN_CONFIG(
        .gpio = snx4 != NULL ? &snx4->gpio : NULL,
        .active_high = active_high,
        .get_dir = __snx4_pin_get_dir,
        .set_dir = __snx4_pin_set_dir,
        .get_func = __snx4_pin_get_func,
        .set_func = __snx4_pin_set_func,
        .get_pull = __snx4_pin_get_pull,
        .set_pull = __snx4_pin_set_pull,
        .get_drive = __snx4_pin_get_drive,
        .set_drive = __snx4_pin_set_drive,
        .dispose = __snx4_pin_dispose,
    );

    if (snx4->snx4165 != NULL) {
        cfg.caps |= GPIO_CAPS_INPUT;
    }

    if (snx4->snx4595 != NULL) {
        cfg.caps |= GPIO_CAPS_OUTPUT;
    }

    pin_nums_t pin_nums = {
        .board = pin_num,
        .chip = pin_num,
        .gpio = pin_num,
    };

    try_fail(io_pin_init(pin, &pin_nums, &cfg));

    // pin->pin_nums.board = pin_num;
    // pin->pin_nums.chip = pin_num;
    // pin->pin_nums.gpio = pin_num;
    // pin->gpio = NULL;
    // pin->pin_num = pin_num;
    // pin->active_high = active_high;
    // // PROPS
    // pin->value.get = NULL;
    // pin->value.set = NULL;
    // pin->dir.get = __snx4_pin_get_dir;
    // pin->dir.set = __snx4_pin_set_dir;
    // pin->func.get = __snx4_pin_get_func;
    // pin->func.set = __snx4_pin_set_func;
    // pin->pull.get = __snx4_pin_get_pull;
    // pin->pull.set = __snx4_pin_set_pull;
    // pin->drive.get = __snx4_pin_get_drive;
    // pin->drive.set = __snx4_pin_set_drive;
    // pin->is_active.get = io_pin_get_active;
    // pin->is_active.set = io_pin_set_active;
    
    return CODE_SUCCESS;
}

#endif
