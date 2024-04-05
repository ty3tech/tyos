#include "t3/stm/board.h"
#include "t3/io/board.h"


typedef struct {
  stm_gpio_port_t *port;
  uint8_t pin_num;
} stm_board_gpio_result_t;



stm_board_gpio_result_t __board_get_gpio_port(stm_board_t *self, pin_number_t pin_num) {
    if (pin_num < GPIOB_PIN_START) {
        return (stm_board_gpio_result_t){ .port = &self->gpioa, .pin_num = stm_gpio_get_pin_index(0, pin_num) };
    }
    else if (pin_num < GPIOC_PIN_START) {
        return (stm_board_gpio_result_t){ .port = &self->gpiob, .pin_num = stm_gpio_get_pin_index(GPIOB_PIN_START, pin_num) };
    }
    else if (pin_num < GPIOD_PIN_START) {
        return (stm_board_gpio_result_t){ .port = &self->gpioc, .pin_num = stm_gpio_get_pin_index(GPIOC_PIN_START, pin_num) };
    }
    else if (pin_num < GPIOH_PIN_START) {
        return (stm_board_gpio_result_t){ .port = &self->gpiod, .pin_num = stm_gpio_get_pin_index(GPIOD_PIN_START, pin_num) };
    }
    else if (pin_num < PINS_TOTAL) {
        return (stm_board_gpio_result_t){ .port = &self->gpioh, .pin_num = stm_gpio_get_pin_index(GPIOH_PIN_START, pin_num) };
    } else {
        raise_error_msgf("invalid gpio pin: %i", pin_num);
    }

    return (stm_board_gpio_result_t){0};
}

struct __io_pin *hal_board_init_io_pin(struct __board *self, struct __io_pin *pin, pin_number_t pin_num) {
    hal_io_pin_init(pin_num);
    stm_board_t *board = (stm_board_t *)self->impl;
    stm_board_gpio_result_t result = __board_get_gpio_port(board, pin_num);
    // result.port->pins[result.pin_num]
    result.port->pin_mask |= (uint16_t)pow(2, result.pin_num);
    return pin;
}

static void __gpio_port_init(stm_gpio_port_t *inst, GPIO_TypeDef *port, uint16_t pin_count) {
    inst->port = port;
    inst->pin_mask = 0;
    inst->pin_count = pin_count;
    inst->pins = (io_pin_t*)talloc(sizeof(io_pin_t) * pin_count);
}

void stm_board_init(stm_board_t *self) {
    self->base.impl = self;
    board_init(&self->base);
    stm_init_gpio();

    __gpio_port_init(&self->gpioa, GPIOA, PINS_PER_PORT);
    __gpio_port_init(&self->gpiob, GPIOB, PINS_PER_PORT);
    __gpio_port_init(&self->gpioc, GPIOC, PINS_PER_PORT);
    __gpio_port_init(&self->gpiod, GPIOD, 2);
    __gpio_port_init(&self->gpioh, GPIOH, 2);

    self->gpio[0] = &self->gpioa;
    self->gpio[1] = &self->gpiob;
    self->gpio[2] = &self->gpioc;
    self->gpio[3] = &self->gpiod;
    self->gpio[4] = &self->gpioh;

    uint16_t pin_num = 0;
    for (int i = 0; i < GPIO_PORT_COUNT; i++) {
        for (int ipin = 0; ipin < self->gpio[i]->pin_count; ipin++) {
            board_init_io_pin(&self->base, &self->gpio[i]->pins[ipin], pin_num++, false);
        }
    }
}
