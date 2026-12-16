#include "t3/io/board.h"
#include "t3/io/cpu.h"
#include "t3/io/pins.h"
#include "t3/io/gpio.h"
#include "t3/io/pwm.h"
#include "t3/io/spi.h"
#include "t3/io/i2c.h"
#include "t3/io/uart.h"
#include "t3/io/adc.h"
#include "t3/io/dma.h"
#include "t3/io/irq.h"
#include "t3/io/storage.h"
#include "t3/core/log.h"
#include "t3/hal/sys.h"


#if OS_CAPS(IO_BOARD)

board_t BOARD_LOCAL;

#if OS_CAPS(IO_GPIO)
static io_pin_t gpio_pins[BOARD_PIN_COUNT];
#endif
#if OS_CAPS(IO_ADC)
static input_adc_t adc_pins[BOARD_ADC_COUNT];
#endif

//**** BOARD FUNCTIONS ****//
board_t *board_get_local() {
    return &BOARD_LOCAL;
}

board_t *board_create_local() {
    try_raise(hal_board_init(&BOARD_LOCAL));
    return &BOARD_LOCAL;
}

board_t *board_create() {
    board_t *board = mem->alloc(sizeof(board_t));
    try_raise(board_init(board, true));
    return board;
}

WEAK code_t hal_board_init(board_t *board) {
    return board_init(board, true);
}

WEAK code_t hal_board_after_init(board_t *board) {
    return CODE_SUCCESS;
}

code_t board_init(board_t *self, bool init_gpio) {
#ifndef BOARD_PIN_COUNT
#error "Board specifications must be defined"
#endif

    validatec(self != NULL, CODE_NULL_REF);
    if (self->is_initialized) {
        return error(CODE_INVALID_STATE, "board is already initialized");
    } else {
        // pre-emptively mark as initialized to prevent recursive init calls
        // and errors due to requesting resources during the init process
        self->is_initialized = true;
    }

    debug("initializing board");

    int i = 0;

#if OS_CAPS(IO_CPU)
    debug("  BOARD_CPU_COUNT: %i", BOARD_CPU_COUNT);
    self->cpu_cnt = BOARD_CPU_COUNT;

    for (i = 0; i < BOARD_CPU_COUNT; i++) {
        cpu_t *cpu = &self->cpu[i];
        try_fail(cpu_init(cpu, i));

        for (i = 0; i < BOARD_CPU_CORE_COUNT; i++) {
            try_fail(cpu_core_init(&cpu->cores[i], cpu, i));
        }
    }
#endif // OS_CAPS(IO_CPU)
#if OS_CAPS(IO_IRQ)
    debug("  BOARD_IRQ_COUNT: %i", BOARD_IRQ_COUNT);
    if_try(irq_ctrl_init(&self->irq)) {
        for (i = 0; i < BOARD_IRQ_COUNT; i++) {
            irq_t *irq = &self->irq.irqs[i];
            irq_init(irq, i);
        }
    }
#endif
#if OS_CAPS(IO_GPIO)
    self->io_pin_cnt = BOARD_PIN_COUNT;
    // TODO: create gpio_controller struct to hold higher level state
    debug("  BOARD_PIN_COUNT: %i", BOARD_PIN_COUNT);
    gpio_ctrl_init(&self->gpio, BOARD_PIN_COUNT, gpio_pins);
    pin_nums_t pin_nums;
    io_pin_config_t pin_config = IO_PIN_CONFIG(
        .gpio = &self->gpio,
    );
    for (i = 0; i < BOARD_PIN_COUNT; i++) {
        hal_io_get_pin_nums(&pin_nums, i, PIN_NUM_SCHEME_GPIO);

        if (!hal_io_pin_reserved(&pin_nums)) {
            pin_config.caps = hal_io_get_pin_caps(&pin_nums);

            io_pin_init(&gpio_pins[i], &pin_nums, &pin_config);
            // TODO: config for how to default GPIO pins? i.e. in/out, high/low, etc.
            io_pin_config_out(&gpio_pins[i], IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);

            if (init_gpio) {
                hal_io_pin_init(&self->gpio.pins[i]);
            }
        } else {
            io_pin_init_reserved(&gpio_pins[i], &self->gpio, &pin_nums);
            debug("gpio pin %i is reserved", i);
        }
    }
#endif
#if OS_CAPS(IO_PWM_OUT)
#ifdef BOARD_PWMOUT_COUNT
    debug("  BOARD_PWMOUT_COUNT: %i", BOARD_PWMOUT_COUNT);
    try(pwm_ctrl_init(&self->pwm));

    // pwmout_config_t pwm_cfg = PWMOUT_CONFIG();
    // pwmout_result_t pwm_result;
    // for (i = 0; i < BOARD_PWMOUT_COUNT; i++) {
    //     pwmout_t *pwm_out = &self->pwm.outputs[i];
    //     try(pwmout_init(pwm_out, i, &pwm_cfg, &pwm_result));
    // }
#else
#warning "CAPS_IO_PWM_OUT: BOARD_PWMOUT_COUNT not defined, skipping PWM initialization"
#endif
#endif
#if OS_CAPS(IO_ADC)
    debug("  BOARD_ADC_COUNT: %i", BOARD_ADC_COUNT);
    self->adc_pin_cnt = BOARD_ADC_COUNT;
    adc_ctrl_config_t adc_ctrl_config = ADC_CTRL_CONFIG();
    adc_ctrl_config.channels = adc_pins;
    adc_ctrl_config.num_channels = BOARD_ADC_COUNT;
    adc_ctrl_config.clock_div = 0;
#ifdef BOARD_ADC_VREF
    adc_ctrl_config.vref = BOARD_ADC_VREF;
#endif
    adc_ctrl_init(&self->adc_ctrl, &adc_ctrl_config);
    // adc_ctrl initializws the adc_pins/channels
    // for (i = 0; i < BOARD_ADC_COUNT; i++) {
    //     input_adc_t *adc = &self->adc[i];
    //     input_adc_init(adc, i, &self->adc_ctrl);
    // }
#endif
#if OS_CAPS(IO_DAC)
    debug("  BOARD_DAC_COUNT: %i", BOARD_DAC_COUNT);
    self->dac_pin_cnt = BOARD_DAC_COUNT;
#endif
#if OS_CAPS(IO_SPI)
    debug("  BOARD_SPI_COUNT: %i", BOARD_SPI_COUNT);
    self->spi_bus_cnt = BOARD_SPI_COUNT;
    for (i = 0; i < BOARD_SPI_COUNT; i++) {
        // TODO: pre-init spi?
        // spi_init_inst_num(&self->spi[i], i);
        self->spi[i].board = self;
        spi_bus_init(&self->spi[i], i);
    }
#endif
#if OS_CAPS(IO_I2C)
    debug("  BOARD_I2C_COUNT: %i", BOARD_I2C_COUNT);
    self->i2c_bus_cnt = BOARD_I2C_COUNT;
    for (i = 0; i < BOARD_I2C_COUNT; i++) {
        self->i2c[i].board = self;
        i2c_bus_init(&self->i2c[i], i);
    }
#endif
#if OS_CAPS(IO_UART)
    debug("  BOARD_UART_COUNT: %i", BOARD_UART_COUNT);
    self->uart_cnt = BOARD_UART_COUNT;
    for (i = 0; i < BOARD_UART_COUNT; i++) {
        uart_t *uart = &self->uart[i];
        uart_init_inst(uart, i);
        uart->board = self;
        uart->inst_num = i;
#if OS_CAPS(IO_IRQ)
        uart->irq = board_get_irq_type(self, IRQ_TYPE_UART, i);
#endif
    }
#endif
#if OS_CAPS(IO_DMA)
    debug("  BOARD_DMA_CH_COUNT: %i", BOARD_DMA_CH_COUNT);
    self->dma_ch_cnt = BOARD_DMA_CH_COUNT;
    self->dma.channel_count = BOARD_DMA_CH_COUNT;
    self->dma.board = self;
    hw_claims_init(&self->dma.claims, 0, BOARD_DMA_CH_COUNT);

    for (i = 0; i < BOARD_DMA_CH_COUNT; i++) {
        dma_channel_t *dma = &self->dma.channels[i];
        dma_ch_init(dma);
        dma->channel = i;
        dma->ctrl = &self->dma;
    }
#endif

#if OS_CAPS(IO_STORAGE)
#ifdef BOARD_STORAGE_DEVICE_COUNT
    self->storage_device_count = BOARD_STORAGE_DEVICE_COUNT;
    for (i = 0; i < BOARD_STORAGE_DEVICE_COUNT; i++) {
        hal_storage_device_init(&self->storage_devices[i], i);
    }
#endif
#endif

    return hal_board_after_init(self);
}

static bool __validate_initialized(board_t *self) {
    if (self == NULL) {
        error(CODE_NULL_REF, "board is NULL");
        return false;
    }
    if (!self->is_initialized) {
        error(CODE_UNINITIALIZED, "board is not initialized");
    }
    return self->is_initialized;
}

#if OS_CAPS(IO_CPU)
cpu_t *board_get_cpu(board_t *self, cpu_id_t cpu_id) {
    if (!__validate_initialized(self)) return NULL;

    cpu_t *cpu = NULL;
    for (int i = 0; i < self->cpu_cnt; i++) {
        if (self->cpu[i].id == cpu_id) {
            return &self->cpu[i];
        }
    }
    return NULL;
}

cpu_core_t *board_get_cpu_core(board_t *self, cpu_id_t cpu_id, inst_num_t core_num) {
    if (!__validate_initialized(self)) return NULL;

    if (core_num >= BOARD_CPU_CORE_COUNT) {
        error(CODE_INVALID_PARAM, "invalid core_num: %i", core_num);
        return NULL;
    }
    
    cpu_t *cpu = board_get_cpu(self, cpu_id);
    
    if (cpu == NULL) {
        error(CODE_INVALID_PARAM, "invalid cpu_id: %i", cpu_id);
        return NULL;
    }
    
    return &cpu->cores[core_num];
}

cpu_core_t *board_get_current_cpu_core(board_t *self) {
    return board_get_cpu_core(self, cpu_get_id(), cpu_get_current_core_num());
}

WEAK cpu_core_t *hal_board_get_available_cpu_core(board_t *self) {
    if (!__validate_initialized(self)) return NULL;

    // TODO: this selection logic could be improved, and/or criteria should be configurable
    if (self == NULL) {
        error(CODE_NULL_REF, "board_get_available_cpu_core: board is NULL");
        return NULL;
    }

    cpu_core_t *avail_core = NULL;
    // assign the proc to a core with the least active procs to balance the load
    for (uint8_t icpu = 0; icpu < BOARD_CPU_COUNT; icpu++) {
        for (uint8_t icore = 0; icore < BOARD_CPU_CORE_COUNT; icore++) {
            if (avail_core == NULL) {
                avail_core = &self->cpu[icpu].cores[icore];
            } else if (!cpu_core_is_active(&self->cpu[icpu].cores[icore])) {
                // TODO: cpu_core priority?
                // if the core is not active, we can use it unless another inactive core with lower priority is also available
                if (avail_core == NULL || avail_core->id < self->cpu[icpu].cores[icore].id) {
                    avail_core = &self->cpu[icpu].cores[icore];
                }
#if OS_CAPS(SYS_PROC)
            } else if (self->cpu[icpu].cores[icore].procs.count < avail_core->procs.count) {
                // if the core has less procs than the current available core, use it
                avail_core = &self->cpu[icpu].cores[icore];
#endif
            } else {
                error(CODE_INVALID_STATE, "board_get_available_cpu_core: no available cpu core found");
                return NULL;
            }
        }
    }
    return avail_core;
}

WEAK code_t hal_board_get_available_cpu(board_t *self, cpu_t **out_cpu) {
    if (!__validate_initialized(self)) return CODE_UNINITIALIZED;

    validatec(self != NULL, CODE_NULL_REF);
    validatec(out_cpu != NULL, CODE_NULL_REF);

    cpu_t *avail_cpu = NULL;
    int proc_count = -1;

    // TODO: better system for determining most available cpu/core
    for (uint8_t icpu = 0; icpu < BOARD_CPU_COUNT; icpu++) {
        for (uint8_t icore = 0; icore < BOARD_CPU_CORE_COUNT; icore++) {
            if (proc_count < 0 || self->cpu[icpu].cores[icore].procs.count < proc_count) {
                proc_count = self->cpu[icpu].cores[icore].procs.count;
                avail_cpu = &self->cpu[icpu];
            }
        }
    }

    if (avail_cpu != NULL) {
        *out_cpu = avail_cpu;
        return CODE_SUCCESS;
    }
    return CODE_NOT_FOUND;
}

cpu_t *board_get_available_cpu(board_t *self) {
    if (!__validate_initialized(self)) return NULL;

    cpu_t *out_cpu = NULL;
    if_try(hal_board_get_available_cpu(self, &out_cpu)) {
        return out_cpu;
    } else {
        error(CODE_NOT_FOUND, "board_get_available_cpu: failed to find available cpu");
        return NULL;
    }
}

cpu_core_t *board_get_available_cpu_core(board_t *self) {
    return hal_board_get_available_cpu_core(self);
}
#endif // OS_CAPS(IO_CPU)

#if OS_CAPS(IO_GPIO)
/* does not check or guarantee a claim on the returned pin */
__attribute__((weak)) io_pin_t *board_get_pin(board_t *self, pin_number_t pin_num, pin_num_scheme_t scheme) {
    if (!__validate_initialized(self)) return NULL;

    return gpio_ctrl_get_pin(&self->gpio, pin_num, scheme);
    
    // if (pin_num < 0 || pin_num >= self->io_pin_cnt) {
    //     error(CODE_INVALID_PARAM, "invalid pin number: %i", pin_num);
    //     return NULL;
    // }
    // return &self->gpio[pin_num];
}


__attribute__((weak)) bool board_can_claim_pin(board_t *self, pin_number_t pin_num, pin_num_scheme_t scheme) {
    if (!__validate_initialized(self)) return false;

    return !hw_claims_is_claimed(&self->gpio.claims, pin_num) 
        && (pin_num >= 0 && pin_num < self->io_pin_cnt)
        && !io_pin_is_reserved(pin_num, scheme);
}

// TODO: claim owner to be passed in. can verify if is already owned. allow for multiple claimants?
io_pin_t *board_claim_pin(board_t *self, pin_number_t pin_num, pin_num_scheme_t scheme) {
    if (!__validate_initialized(self)) return NULL;

    if (io_pin_is_reserved(pin_num, scheme)) {
        error(CODE_INVALID_PARAM, "pin %i is reserved", pin_num);
        return NULL;
    } else {
        return gpio_ctrl_claim_pin(&self->gpio, pin_num, scheme);
    }
    
    // code_t result = board_try_claim_pin(self, pin_num, NULL);

    // if (result != CODE_SUCCESS) {
    //     error(result, "failed to claim io_pin %i", pin_num);
    //     return NULL;
    // }
    // return &self->gpio[pin_num];
}

bool board_try_claim_pin(board_t *self, pin_number_t pin_num, pin_num_scheme_t scheme, io_pin_t *out_pin) {
    if (!__validate_initialized(self)) return false;

    return gpio_ctrl_try_claim_pin(&self->gpio, pin_num, scheme, out_pin != NULL ? &out_pin : NULL);
    
    // if (!board_can_claim_pin(self, pin_num)) {
    //     return error(CODE_ALREADY_CLAIMED, "pin: %i is already claimed", pin_num);
    // }
    
    // code_t result = hw_claims_request(&self->gpio.claims, pin_num);
    // if (result != CODE_SUCCESS) {
    //     return error(result, "failed to claim io_pin %i", pin_num);
    // }

    // debug("pin %u claimed", pin_num);

    // out_pin = &self->gpio[pin_num];
    // return CODE_SUCCESS;
}

bool board_release_pin(board_t *self, pin_number_t pin_num, pin_num_scheme_t scheme) {
    if (!__validate_initialized(self)) return false;

    io_pin_t *pin = board_get_pin(self, pin_num, scheme);
    if (pin == NULL) {
        error(CODE_INVALID_ARGS, "invalid pin_num: %i", pin_num);
        return false;
    }
    return gpio_ctrl_release_pin(&self->gpio, pin);
}

#endif

#if OS_CAPS(IO_PWM_OUT)
code_t board_claim_available_pwmout(board_t *self, pwmout_t **out_pwmout) {
    if (!__validate_initialized(self)) return CODE_UNINITIALIZED;

    try_fail(board_get_available_pwmout(self, out_pwmout));

    if (*out_pwmout == NULL) {
        return error(CODE_RESOURCE_UNAVAILABLE, "no available pwmout found");
    }

    if (!hw_claims_try(&self->pwm.claims, (*out_pwmout)->inst_num, true)) {
        return error(CODE_CLAIM_FAIL, "pwmout %i is already claimed", (*out_pwmout)->inst_num);
    }

    return CODE_SUCCESS;
}

code_t board_claim_pwmout(board_t *self, inst_num_t inst_num, pwmout_t **out_pwmout) {
    if (!__validate_initialized(self)) return CODE_UNINITIALIZED;

    validatec(self != NULL, CODE_NULL_REF);
    validatec(out_pwmout != NULL, CODE_NULL_REF);

    if (inst_num < 0 || inst_num >= BOARD_PWMOUT_COUNT) {
        return error(CODE_INVALID_PARAM, "invalid pwmout inst_num: %i", inst_num);
    }

    if (!hw_claims_try(&self->pwm.claims, inst_num, true)) {
        return error(CODE_CLAIM_FAIL, "pwmout %i is already claimed", inst_num);
    }

    *out_pwmout = &self->pwm.outputs[inst_num];

    return CODE_SUCCESS;
}

code_t board_get_available_pwmout(board_t *self, pwmout_t **out_pwmout) {
    if (!__validate_initialized(self)) return CODE_UNINITIALIZED;

    validatec(self != NULL, CODE_NULL_REF);
    validatec(out_pwmout != NULL, CODE_NULL_REF);

    inst_num_t available_inst = hw_claims_find_available(&self->pwm.claims);

    if (available_inst == INST_NUM_INVALID || available_inst >= BOARD_PWMOUT_COUNT) {
        return error(CODE_RESOURCE_UNAVAILABLE, "no available pwmout found");
    }
    
    return board_get_pwmout(self, available_inst, out_pwmout);
}

code_t board_get_pwmout(board_t *self, inst_num_t inst_num, pwmout_t **out_pwmout) {
    if (!__validate_initialized(self)) return CODE_UNINITIALIZED;

    validatec(self != NULL, CODE_NULL_REF);
    validatec(out_pwmout != NULL, CODE_NULL_REF);

    if (inst_num < 0 || inst_num >= BOARD_PWMOUT_COUNT) {
        return error(CODE_INVALID_PARAM, "invalid pwmout inst_num: %i", inst_num);
    }

    *out_pwmout = &self->pwm.outputs[inst_num];

    return CODE_SUCCESS;
}
#endif

#if OS_CAPS(IO_UART)
__attribute__((weak)) uart_t *board_get_uart(board_t *self, inst_num_t inst_num) {
    if (!__validate_initialized(self)) return NULL;

    // TODO: validation, return code_t
    return &self->uart[inst_num];
}
#endif

#if OS_CAPS(IO_SPI)
__attribute__((weak)) spi_bus_t *board_get_spi(board_t *self, inst_num_t inst_num) {
    if (!__validate_initialized(self)) return NULL;

    // TODO: validation, return code_t
    if (inst_num >= BOARD_SPI_COUNT) {
        error(CODE_INVALID_INST, "invalid spi number: %i", inst_num);
        return NULL;
    }
    return &self->spi[inst_num];
}
#endif

#if OS_CAPS(IO_ADC)
__attribute__((weak)) input_adc_t *board_get_adc(board_t *self, inst_num_t inst_num) {
    if (!__validate_initialized(self)) return NULL;

    // TODO: validation, return code_t
    if (inst_num >= BOARD_ADC_COUNT) {
        error(CODE_INVALID_INST, "invalid adc number: %i", inst_num);
        return NULL;
    }
    hal_adc_select(inst_num);
    return &self->adc_ctrl.channels[inst_num];
}

input_adc_t *board_claim_adc(board_t *self, inst_num_t inst_num) {
    if (!__validate_initialized(self)) return NULL;

    input_adc_t *adc = board_get_adc(self, inst_num);
    if (adc == NULL) {
        error(CODE_INVALID_PARAM, "invalid adc number: %i", inst_num);
        return NULL;
    }
    code_t result = adc_ctrl_claim_ch(&self->adc_ctrl, inst_num, adc);
    if (result != CODE_SUCCESS) {
        error(result, "failed to claim adc channel %i", inst_num);
        return NULL;
    }
    return adc;
}
#endif

#if OS_CAPS(IO_DMA)
dma_channel_t *board_get_dma_ch(board_t *self, inst_num_t inst_num) {
    if (!__validate_initialized(self)) return NULL;

    if (inst_num >= BOARD_DMA_CH_COUNT) {
        error(CODE_INVALID_PARAM, "invalid dma channel number: %i", inst_num);
        return NULL;
    }
    return &self->dma.channels[inst_num];
}

// Claiming a DMA channel. The framework's claim (self->dma.claims) is the one that counts
// and is taken and given back here and in dma_ch_release, nowhere else. A port that has its
// own bookkeeping (an SDK with channel claims) is told through hal_dma_ch_claim and
// hal_dma_ch_release, and can keep a channel from being handed out at all with
// hal_dma_ch_is_available.
code_t board_claim_dma_ch(board_t *self, inst_num_t inst_num, dma_channel_t **dma_out) {
    if (!__validate_initialized(self)) return CODE_UNINITIALIZED;
    validatec(dma_out != NULL, CODE_NULL_REF);

    if (inst_num >= self->dma.channel_count) {
        return error(CODE_INVALID_PARAM, "invalid dma channel number: %i", inst_num);
    }

    dma_channel_t *dma = &self->dma.channels[inst_num];

    if (!hal_dma_ch_is_available(dma)) {
        return error(CODE_CLAIM_FAIL, "dma channel %i is in use outside the framework", inst_num);
    }

    if (!hw_claims_try(&self->dma.claims, inst_num, true)) {
        return error(CODE_CLAIM_FAIL, "dma channel %i is already claimed", inst_num);
    }

    if_not_try(hal_dma_ch_claim(dma)) {
        code_t result = _os_code;
        hw_claims_try(&self->dma.claims, inst_num, false);
        return error(result, "dma channel %i could not be claimed in the port", inst_num);
    }

    *dma_out = dma;
    debug("dma channel %i claimed", inst_num);
    return CODE_SUCCESS;
}

// claims the first channel that neither the framework nor the port has in use
code_t board_claim_available_dma_ch(board_t *self, dma_channel_t **dma_out) {
    if (!__validate_initialized(self)) return CODE_UNINITIALIZED;
    validatec(dma_out != NULL, CODE_NULL_REF);

    for (inst_num_t i = 0; i < self->dma.channel_count; i++) {
        if (!hw_claims_is_claimed(&self->dma.claims, i) && hal_dma_ch_is_available(&self->dma.channels[i])) {
            return board_claim_dma_ch(self, i, dma_out);
        }
    }

    return error(CODE_RESOURCE_UNAVAILABLE, "no dma channel is available");
}

// the same as dma_ch_release on the channel: stops and deactivates it if needed, then gives
// it back in the port and in the framework
code_t board_release_dma_ch(board_t *self, inst_num_t inst_num) {
    if (!__validate_initialized(self)) return CODE_UNINITIALIZED;

    if (inst_num >= self->dma.channel_count) {
        return error(CODE_INVALID_PARAM, "invalid dma channel number: %i", inst_num);
    }

    if (!hw_claims_is_claimed(&self->dma.claims, inst_num)) {
        return error(CODE_CLAIM_FAIL, "dma channel %i is not claimed", inst_num);
    }

    return dma_ch_release(&self->dma.channels[inst_num]);
}
#endif

#if OS_CAPS(IO_IRQ)
bool board_irq_inst_num_is_valid(board_t *self, inst_num_t inst_num) {
    if (!__validate_initialized(self)) return false;

    return (inst_num >= 0 && inst_num < self->irq.irq_cnt);
}

irq_t *board_get_irq(board_t *self, inst_num_t inst_num) {
    if (!__validate_initialized(self)) return NULL;

    if (inst_num >= self->irq.irq_cnt) {
        error(CODE_INVALID_PARAM, "invalid irq number: %i", inst_num);
        return NULL;
    }

    return &self->irq.irqs[inst_num];
}

// TODO: irq claims to prevent conflicts
irq_t *board_get_irq_type(board_t *self, irq_type_t type, inst_num_t sub_inst_num) {
    if (!__validate_initialized(self)) return NULL;

    inst_num_t irq_inst = hal_irq_get_type_inst(type, sub_inst_num);
    irq_t *irq = board_get_irq(self, irq_inst);

    if (irq != NULL) {
        if (irq->type != type) {
            warn("irq type mismatch: expected %i, got %i", type, irq->type);
        }
        irq->sub_inst_num = sub_inst_num;
    } else {
        error(CODE_NOT_FOUND, "irq not found for type: %i, sub_inst: %i", type, sub_inst_num);
    }

    return irq;
}

irq_t *board_get_gpio_irq(board_t *self, pin_number_t pin_num) {
    if (!__validate_initialized(self)) return NULL;

    irq_t *irq = board_get_irq_type(self, IRQ_TYPE_GPIO, pin_num);
    irq->sub_inst_num = pin_num;
    return irq;
}

code_t io_pin_irq_set_enabled(io_pin_t *self, bool enabled) {
    irq_t *irq = board_get_gpio_irq(&BOARD_LOCAL, self->pin_nums.gpio);

    if (irq == NULL) {
        return error(CODE_NOT_FOUND, "gpio[%i] does not have irq", self->pin_nums.gpio);
    }

    if (enabled) {
        return irq_enable(irq);
    } else {
        return irq_disable(irq);
    }
}

code_t io_pin_irq_add_callback(io_pin_t *self, event_handler_t callback, void *state) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(callback != NULL, CODE_NULL_REF);
    
    irq_t *irq = board_get_gpio_irq(&BOARD_LOCAL, self->pin_nums.gpio);

    if (irq == NULL) {
        return error(CODE_NOT_FOUND, "gpio[%i] does not have irq", self->pin_nums.gpio);
    }

    try_fail(event_manager_subscribe(&irq->events, &IRQ_EVENT_GPIO, callback, state != NULL ? state : self));

    if (!irq->enabled) {
        // if the irq is not enabled, enable it
        code_t result = irq_enable(irq);
        if (FAILURE) {
            error(result, "failed to enable irq for gpio[%i]", self->pin_nums.gpio);
            return CODE_PARTIAL_SUCCESS;
        }
    }

    return CODE_SUCCESS;
}

code_t io_pin_irq_remove_callback(io_pin_t *self, event_handler_t callback) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(callback != NULL, CODE_NULL_REF);
    
    irq_t *irq = board_get_gpio_irq(&BOARD_LOCAL, self->pin_nums.gpio);

    if (irq == NULL) {
        return error(CODE_NOT_FOUND, "gpio[%i] does not have irq", self->pin_nums.gpio);
    }

    try_fail(event_manager_unsubscribe(&irq->events, &IRQ_EVENT_GPIO, callback));

    if (event_manager_is_empty(&irq->events)) {
        // if there are no more callbacks, disable the irq
        code_t result = irq_disable(irq);
        if (FAILURE) {
            error(result, "failed to disable irq for gpio[%i]", self->pin_nums.gpio);
            return CODE_PARTIAL_SUCCESS;
        }
    }

    return CODE_SUCCESS;
}

irq_mask_tr board_get_irq_user_mask(board_t *self) {
    if (!__validate_initialized(self)) return 0;

    return irq_ctrl_get_user_mask(&self->irq);
}

irq_mask_tr board_get_irq_hardware_mask(board_t *self) {
    if (!__validate_initialized(self)) return 0;

    return irq_ctrl_get_hardware_mask(&self->irq);
}
#endif

#if OS_CAPS(IO_I2C)
i2c_bus_t *board_get_i2c(board_t *self, inst_num_t inst) {
    if (!__validate_initialized(self)) return NULL;

    if (inst >= BOARD_I2C_COUNT) {
        error(CODE_INVALID_PARAM, "invalid i2c number: %i", inst);
        return NULL;
    }
    return &self->i2c[inst];
}
#endif

#if OS_CAPS(IO_STORAGE)

storage_device_t *board_get_storage_device(board_t *self, id64_t dev_id) {
    for (slen_t i = 0; i < self->storage_device_count; i++) {
        if (self->storage_devices[i].id == dev_id) {
            return &self->storage_devices[i];
        }
    }
    return NULL;
}

#endif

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

// void board_print_size() {
//     // TODO: update or get rid of?
//     printf("calculating sizes");
//     size_t base = sizeof(board_t);
//     size_t pins = (sizeof(io_pin_t) * BOARD_PIN_COUNT) + (sizeof(io_pin_t*) * BOARD_PIN_COUNT);
//     size_t adc = (sizeof(input_adc_t) * BOARD_ADC_COUNT) + (sizeof(input_adc_t*) * BOARD_ADC_COUNT);
//     size_t uart = (sizeof(uart_t) * BOARD_UART_COUNT) + (sizeof(uart_t*) * BOARD_UART_COUNT);
    
//     printf("base: %i bytes", base);
//     printf("pins: %i bytes", pins);
//     printf("adc: %i bytes", adc);
//     // printf("uart: %i bytes", uart);
//     printf("total: %i bytes", base + pins + adc + uart);
// }

WEAK code_t hal_board_get_hw_device_addr(board_t *self, hw_device_type_t type, inst_num_t inst_num, hw_device_t *device) {
    device->base_addr = NULL;
    return CODE_UNSUPPORTED;
}


code_t board_get_hw_device_at(board_t *self, ptr_t addr, hw_device_t **out_device) {

}

code_t board_get_hw_devices(board_t *self, hw_device_criteria_t *crit, hw_device_t **out_devices, inst_num_t *out_count);

#endif