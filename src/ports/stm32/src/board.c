#include "t3/stm/board.h"
#include "t3/stm/uart.h"
#include "t3/io/board.h"
#include "t3/hal/uart.h"


bool __gpio_initialized = false;

stm_board_t stm_board_inst = {0};
static volatile stm_board_gpio_result_t __result = {0};

static void __stm_board_get_gpio(stm_board_t *self, pin_number_t pin_num) {
    uint8_t c = 0;
    stm_gpio_port_t *inst_num = NULL;
    
    for (uint8_t i = 0; i < GPIO_PORT_COUNT; i++) {
        if (pin_num < (c + self->gpio[i]->pin_count)) {
            inst_num = self->gpio[i];
            break;
        } else {
            c += self->gpio[i]->pin_count;
        }
    }

    if (inst_num == NULL) {
        if (pin_num < c) {
            inst_num = self->gpio[GPIO_PORT_COUNT - 1];
        } else {
            raise_error_msgf("invalid pin_num: %i", pin_num);
            __result = (stm_board_gpio_result_t){0};
            // return (stm_board_gpio_result_t){0};
        }
    }

    __result.inst_num = inst_num;
    __result.pin_num = stm_gpio_get_pin_index(inst_num->pin_start, pin_num);
    __result.pin_mask = stm_gpio_get_pin_mask(inst_num->pin_start, pin_num);
    // return (stm_board_gpio_result_t){ 
    //     .inst_num = inst_num, 
    //     .pin_num = stm_gpio_get_pin_index(inst_num->pin_start, pin_num),
    //     .pin_mask = stm_gpio_get_pin_mask(inst_num->pin_start, pin_num),
    // };
}

// void hal_io_pin_init(io_pin_t *self) {
//     stm_board_t *board = (stm_board_t *)self->parent;
//     __stm_board_get_gpio(board, self->pin_num);
//     __result.inst_num->pin_mask |= (uint16_t)pow(2, __result.pin_num);
// }

// struct __io_pin *hal_board_init_io_pin(struct __board *self, struct __io_pin *pin, pin_number_t pin_num) {
//     hal_io_pin_init(pin_num);
//     stm_board_t *board = (stm_board_t *)self->impl;
//     __stm_board_get_gpio(board, pin_num);
//     // result.inst_num->pins[result.pin_num]
//     __result.inst_num->pin_mask |= (uint16_t)pow(2, __result.pin_num);
//     return pin;
// }

static void __gpio_port_init(stm_gpio_port_t *inst, GPIO_TypeDef *inst_num, pin_number_t start, uint16_t pin_count) {
    inst->inst_num = inst_num;
    inst->pin_mask = 0;
    inst->pin_count = pin_count;
    inst->pin_start = start;
    // size_t s = sizeof(io_pin_t) * pin_count;
    
    // inst->pins = (io_pin_t*)mem->alloc(sizeof(io_pin_t) * pin_count);
    inst->pins = malloc(sizeof(io_pin_t) * pin_count);
}


board_t *hal_board_create() {
    // TODO: need board abstracted enough to init and use it only through hal layer
    stm_board_init(&stm_board_inst);

    return &stm_board_inst.base;
}

void stm_board_init(stm_board_t *self) {
    self->base.impl = self;
    board_init(&self->base);

    self->gpio[0] = &self->gpio1;
    self->gpio[1] = &self->gpio2;
    self->gpio[2] = &self->gpio3;
    self->gpio[3] = &self->gpio4;
    
    uint8_t start = 0;
    for (uint8_t iport = 0; iport < GPIO_PORT_COUNT; iport++) {
        __gpio_port_init(self->gpio[iport], GPIO_PORT(iport), start, GPIO_PORT_PINS(iport));
        start += GPIO_PORT_PINS(iport);
    }

    uint16_t pin_num = 0;
    for (int iport = 0; iport < GPIO_PORT_COUNT; iport++) {
        for (int ipin = 0; ipin < self->gpio[iport]->pin_count; ipin++) {
            io_pin_init(&self->gpio[iport]->pins[ipin], self, pin_num, true);
            hal_io_pin_init(&self->gpio[iport]->pins[ipin]);
            self->gpio[iport]->pin_mask |= stm_gpio_get_pin_mask(self->gpio[iport]->pin_start, pin_num++);
        }
    }

    for (int iuart = 0; iuart < UART_INST_COUNT; iuart++) {
        self->uart[iuart].caps = 0;
        self->uart[iuart].impl = NULL;
        self->uart[iuart].inst_num = 0;
        self->uart[iuart].stream.impl = NULL;
    }
}

io_pin_t *hal_board_get_pin(board_t *self, pin_number_t pin_num) {
    stm_board_t *board = (stm_board_t *)self->impl;

    __stm_board_get_gpio(board, pin_num);

    if (__result.pin_num < __result.inst_num->pin_count) {
        return &__result.inst_num->pins[__result.pin_num];
    } else {
        fatal_error("invalid pin_num: %i", pin_num);
        return NULL;
    }
}

uart_t *hal_board_get_uart(board_t *self, pin_number_t inst_num) {
    // UART_INST(inst_num)
    stm_board_t *board = self->impl;

    uart_t *inst = &board->uart[inst_num];
    if (inst->impl == NULL) {
        t3_hal_uart_init(inst, inst_num, STREAM_CAPS_READ | STREAM_CAPS_WRITE);
    }

    return inst;
}