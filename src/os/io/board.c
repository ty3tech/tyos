#include "t3/io/board.h"
#include "t3/io/pins.h"
#include "t3/io/spi.h"
#include "t3/io/i2c.h"
#include "t3/io/uart.h"
#include "t3/io/adc.h"
#include "t3/io/dma.h"
#include "t3/io/irq.h"
#include "t3/log.h"


//**** HW_CLAIM FUNCTIONS ****//
static bool __is_claimed(inst_num_t inst_num, claims_mask_t *claims) {
    return *claims & (1 << inst_num);
}

static bool __try_claim(inst_num_t inst_num, claims_mask_t *claims, bool claim) {
    if (__is_claimed(inst_num, claims)) {
        return false;
    } else {
        *claims |= (claim << inst_num);
        return true;
    }
}

code_t hw_claim_request_any(hw_claim_t *self, inst_num_t *claim_out) {
    for (inst_num_t i = self->min_allowed; i < self->max_allowed; i++) {
        if (__try_claim(i, &self->mask, true)) {
            claim_out = &i;
            return CODE_SUCCESS;
        }
    }
    return error(CODE_CLAIM_FAIL, "no resources available");
}

code_t hw_claim_request(hw_claim_t *self, inst_num_t inst_num) {
    if (inst_num < self->min_allowed || inst_num > self->max_allowed) {
        return error(CODE_CLAIM_FAIL, "resource %i is out of range", inst_num);
    }

    if (__try_claim(inst_num, &self->mask, true)) {
        return CODE_SUCCESS;
    } else {
        return error(CODE_CLAIM_FAIL, "resource %i is already claimed", inst_num);
    }
}

code_t hw_claim_release(hw_claim_t *claims, inst_num_t inst_num) {
    if (__try_claim(inst_num, &claims->mask, false)) {
        return CODE_SUCCESS;
    } else {
        return error(CODE_CLAIM_FAIL, "resource %i is not claimed", inst_num);
    }
}

len_t hw_claim_available(hw_claim_t *claims) {
    len_t count = 0;
    for (inst_num_t i = claims->min_allowed; i < claims->max_allowed; i++) {
        if (__is_claimed(i, &claims->mask) == false) {
            count++;
        }
    }
    return count;
}

len_t hw_claim_consumed(hw_claim_t *claims) {
    len_t count = 0;
    for (inst_num_t i = claims->min_allowed; i < claims->max_allowed; i++) {
        if (__is_claimed(i, &claims->mask) != 0) {
            count++;
        }
    }
    return count;
}

void hw_claim_print(hw_claim_t *claims, bool claimed, bool available) {
    for (inst_num_t i = claims->min_allowed; i < claims->max_allowed; i++) {
        if (__is_claimed(i, &claims->mask)) {
            if (claimed) {
                debug("  -[%i] claimed", i);
            }
        } else {
            if (available) {
                debug("  +[%i] available", i);
            }
        }
    }
}


//**** BOARD FUNCTIONS ****//
board_t *board_create() {
    return hal_board_create();
}

code_t board_init(board_t *self, bool init_gpio) {
#ifndef BOARD_PIN_COUNT
#error "Board specifications must be defined"
#endif
    self->io_pin_cnt = BOARD_PIN_COUNT;
    self->adc_pin_cnt = BOARD_ADC_COUNT;
    self->dac_pin_cnt = BOARD_DAC_COUNT;
    self->spi_bus_cnt = BOARD_SPI_COUNT;
    self->i2c_bus_cnt = BOARD_I2C_COUNT;
    self->uart_cnt = BOARD_UART_COUNT;
    self->dma_ch_cnt = BOARD_DMA_CH_COUNT;
    self->cpu_cnt = BOARD_CPU_COUNT;
    self->irq_cnt = BOARD_IRQ_COUNT;

    self->gpio_claims.mask = 0;
    self->gpio_claims.min_allowed = 0;
    self->gpio_claims.max_allowed = BOARD_PIN_COUNT;

    int i = 0;


    for (i = 0; i < BOARD_CPU_COUNT; i++) {
        self->cpu_cores[i].core_num = i;
        cpu_core_init(&self->cpu_cores[i], i);
    }

    for (i = 0; i < BOARD_IRQ_COUNT; i++) {
        irq_t *irq = &self->irq[i];
        irq_init(irq, i);
    }

    for (i = 0; i < BOARD_PIN_COUNT; i++) {
        io_pin_init(&self->gpio[i], self, i, true);
        self->gpio[i].board = self;
        
        if (init_gpio) {
            hal_io_pin_init(&self->gpio[i]);
        }
    }

    for (i = 0; i < BOARD_ADC_COUNT; i++) {
        input_adc_t *adc = &self->adc[i];
        input_adc_init(adc, i);
        adc->parent = self;
    }
    
    for (i = 0; i < BOARD_SPI_COUNT; i++) {
        // TODO: pre-init spi?
        // spi_init_inst_num(&self->spi[i], i);
        self->spi[i].board = self;
        spi_init_inst(&self->spi[i], i);
    }

    for (i = 0; i < BOARD_I2C_COUNT; i++) {
        i2c_t *i2c = &self->i2c[i];
        i2c->board = self;
        i2c_init_inst(i2c, i);
    }

    for (i = 0; i < BOARD_UART_COUNT; i++) {
        uart_t *uart = &self->uart[i];
        uart_reset(uart, i);
        uart->board = self;
        uart->inst_num = i;
    }

    self->dma.channel_count = BOARD_DMA_CH_COUNT;
    self->dma.board = self;
    self->dma.claims = 0;

    for (i = 0; i < BOARD_DMA_CH_COUNT; i++) {
        dma_channel_t *dma = &self->dma.channels[i];
        dma_ch_reset(dma);
        dma->channel = i;
        dma->ctrl = &self->dma;
    }

    for (i = 0; i < BOARD_CPU_COUNT; i++) {
        cpu_t *cpu = &self->cpu[i];
        cpu->id = i;
        cpu->error = CODE_SUCCESS;

        if (i == 0) {
            cpu->proc = &main_proc;
        } else {
            cpu->proc = NULL;
        }
    }
  
    return CODE_SUCCESS;
}

/* does not check or guarantee a claim on the returned pin */
__attribute__((weak)) io_pin_t *board_get_pin(board_t *self, pin_number_t pin_num) {
    if (pin_num < 0 || pin_num >= self->io_pin_cnt) {
        error(CODE_INVALID_PARAM, "invalid pin number: %i", pin_num);
        return NULL;
    }
    return &self->gpio[pin_num];
}

__attribute__((weak)) bool hal_board_can_claim_pin(board_t *self, pin_number_t pin_num) {
    return true;
}

__attribute__((weak)) bool board_can_claim_pin(board_t *self, pin_number_t pin_num) {
    return !__is_claimed(pin_num, &self->gpio_claims.mask) 
        && (pin_num >= 0 && pin_num < self->io_pin_cnt)
        && !hal_io_pin_reserved(pin_num);
}

// TODO: claim owner to be passed in. can verify if is already owned. allow for multiple claimants?
__attribute__((weak)) code_t board_claim_pin(board_t *self, pin_number_t pin_num, io_pin_t *out_pin) {
    if (!board_can_claim_pin(self, pin_num)) {
        return error(CODE_ALREADY_CLAIMED, "pin: %i is already claimed", pin_num);
    }
    
    code_t result = hw_claim_request(&self->gpio_claims, pin_num);
    if (result != CODE_SUCCESS) {
        return error(result, "failed to claim io_pin %i", pin_num);
    }

    debug("pin %u claimed", pin_num);

    out_pin = &self->gpio[pin_num];
    return CODE_SUCCESS;
}

__attribute__((weak)) uart_t *board_get_uart(board_t *self, inst_num_t inst_num) {
    // TODO: validation, return code_t
    return &self->uart[inst_num];
}

__attribute__((weak)) spi_t *board_get_spi(board_t *self, inst_num_t inst_num) {
    // TODO: validation, return code_t
    return &self->spi[inst_num];
}

__attribute__((weak)) input_adc_t *board_get_adc(board_t *self, inst_num_t inst_num) {
    // TODO: validation, return code_t
    hal_adc_select(inst_num);
    return &self->adc[inst_num];
}

__attribute__((weak)) code_t board_claim_dma_ch(board_t *self, inst_num_t inst_num, dma_channel_t **dma_out) {
    if (__try_claim(inst_num, &self->dma.claims, true)) {
        *dma_out = &self->dma.channels[inst_num];
        debug("dma channel %i claimed", inst_num);
    } else {
        return error(CODE_CLAIM_FAIL, "dma channel %i is already claimed", inst_num);
    }
    return CODE_SUCCESS;
}

__attribute__((weak)) code_t hal_board_claim_available_dma_ch(board_t *board, inst_num_t *ch_out) {
    // return first inst from board that isn't in used
    for (int i = 0; i < board->dma.channel_count; i++) {
        if ((board->dma.claims & (1 << i)) == 0) {
            return i;
        }
    }
    return CODE_RESOURCE_UNAVAILABLE;
}

code_t board_claim_available_dma_ch(board_t *board, dma_channel_t **dma_out) {
    inst_num_t ch_out;
    code_t result = hal_board_claim_available_dma_ch(board, &ch_out);

    if (result == CODE_SUCCESS) {
        return board_claim_dma_ch(board, ch_out, dma_out);
    } else {
        return error(result, "failed to find available dma channel");
    }
}

__attribute__((weak)) code_t board_release_dma_ch(board_t *self, inst_num_t inst_num) {
    if (__try_claim(inst_num, &self->dma.claims, false)) {
        return CODE_SUCCESS;
    } else {
        return error(CODE_CLAIM_FAIL, "dma channel %i is not claimed", inst_num);
    }
}

cpu_core_t *board_get_cpu_core(board_t *self, inst_num_t core_num) {
    return &self->cpu_cores[core_num];
}

cpu_core_t *board_get_current_cpu_core(board_t *self) {
    return board_get_cpu_core(self, cpu_get_core_num());
}

irq_t *board_get_irq(board_t *self, inst_num_t inst_num) {
    if (inst_num >= self->irq_cnt) {
        error(CODE_INVALID_PARAM, "invalid irq number: %i", inst_num);
        return NULL;
    }

    return &self->irq[inst_num];
}

irq_t *board_get_irq_type(board_t *self, irq_type_t type, inst_num_t sub_inst_num) {
    inst_num_t irq_inst = hal_irq_get_type_inst(type, sub_inst_num);
    return board_get_irq(self, irq_inst);
}

irq_t *board_get_gpio_irq(board_t *self, pin_number_t pin_num) {
    irq_t *irq = board_get_irq_type(self, IRQ_TYPE_GPIO, pin_num);
    irq->sub_inst_num = pin_num;
    return irq;
}

irq_mask_tr board_get_irq_user_mask(board_t *self) {
    irq_mask_tr mask = 0;
    for (int i = 0; i < self->irq_cnt; i++) {
        irq_t *irq = &self->irq[i];
        if (has_flags(irq->flags, IRQ_FLAG_USER)) {
            set_flags(mask, i, true);
        }
    }
    return mask;
}

irq_mask_tr board_get_irq_hardware_mask(board_t *self) {
    irq_mask_tr mask = 0;
    for (int i = 0; i < self->irq_cnt; i++) {
        irq_t *irq = &self->irq[i];
        if (has_flags(irq->flags, IRQ_FLAG_HARDWARE)) {
            set_flags(mask, i, true);
        }
    }
    return mask;
}

i2c_t *board_get_i2c(board_t *self, inst_num_t inst) {
    if (inst >= BOARD_I2C_COUNT) {
        error(CODE_INVALID_PARAM, "invalid i2c number: %i", inst);
        return NULL;
    }
    return &self->i2c[inst];
}

// irq_t *board_get_irq_by_type(board_t *self, irq_type_t type) {
//     if (inst_num >= self->irq_cnt) {
//         error(CODE_INVALID_PARAM, "invalid irq number: %i", inst_num);
//         return NULL;
//     }

//     return &self->irq[inst_num];
// }

// overridable hal implementation
// __attribute__((weak)) void hal_io_pin_init(pin_number_t pin_num) { }

// __attribute__((weak)) struct __io_pin *hal_board_init_io_pin(struct __board *self, struct __io_pin *pin, pin_number_t pin_num) {
//     hal_io_pin_init(pin->pin_num);
//     return pin;
// }

// io_pin_t *board_init_io_pin(board_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high) {
//     io_pin_init(pin, self, pin_num, active_high);
//     pin->value.get = &io_pin_get_value;
//     pin->value.set = &io_pin_set_value;
//     pin->input_mode = &io_pin_input;
//     pin->output_mode = &io_pin_output;
//     hal_board_init_io_pin(self, pin, pin->pin_num);
//     return pin;
// }

void board_print_size() {
    // TODO: update or get rid of?
    printf("calculating sizes");
    size_t base = sizeof(board_t);
    size_t pins = (sizeof(io_pin_t) * BOARD_PIN_COUNT) + (sizeof(io_pin_t*) * BOARD_PIN_COUNT);
    size_t adc = (sizeof(input_adc_t) * BOARD_ADC_COUNT) + (sizeof(input_adc_t*) * BOARD_ADC_COUNT);
    size_t uart = (sizeof(uart_t) * BOARD_UART_COUNT) + (sizeof(uart_t*) * BOARD_UART_COUNT);
    
    printf("base: %i bytes", base);
    printf("pins: %i bytes", pins);
    printf("adc: %i bytes", adc);
    // printf("uart: %i bytes", uart);
    printf("total: %i bytes", base + pins + adc + uart);
}