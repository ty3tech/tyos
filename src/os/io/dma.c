#include "t3/io/dma.h"
#include "t3/io/board.h"
#include "t3/io/spi.h"
#include "t3/core/log.h"

#if HAL_CAPS(DMA)

#if HAL_CAPS(PIO)
// TODO: this lib shouln't be aware of pio_inst_t, would break when SEPARATE_LIBS is on...
// #include "t3/rp2/pio.h"
#endif


static event_t __on_dma_finished_manually = {0};

static void __dma_periph_reset(dma_periph_t *self) {
    self->type = DMA_PERIPH_NONE;
    self->impl = NULL;
    self->write_addr = NULL;
    self->read_addr = NULL;
    self->auto_increment = false;
}

static bool __validate_inst_num(inst_num_t inst, inst_num_t max) {
    debug("validating inst_num %i < %i", inst, max);
    return inst < max;
}

static code_t __get_dma_periph(board_t *board, dma_periph_t *periph, void *id) {
    if (periph->type == DMA_PERIPH_RAM) {
        if (periph->impl == id) {
            return CODE_NO_CHANGE;
        }
        periph->impl = id;
        periph->write_addr = id;
        periph->read_addr = id;
        // TODO: are streams necessary?
        // if so this could be a bin_stream
        // they only seem necessary for a bitbang version of DMA since it will be handling the data
        periph->stream = NULL; 
        // TODO: auto inc RAM by default?
        periph->auto_increment = true;
#if HAL_CAPS(UART)
    } else if (periph->type == DMA_PERIPH_UART) {
        inst_num_t inst = *(inst_num_t*)id;
        if (!__validate_inst_num(inst, board->uart_cnt)) {
            return error(CODE_INVALID_PARAM, "invalid uart inst_num: %i", inst);
        }
        uart_t *uart = board_get_uart(board, inst);

        if (periph->impl == uart) {
            return CODE_NO_CHANGE;
        }
        
        periph->impl = uart;
        periph->stream = &uart->stream;
        periph->auto_increment = false;
#endif
#if HAL_CAPS(SPI)
    } else if (periph->type == DMA_PERIPH_SPI_SLAVE) {
        spi_slave_inst_num_t *inst = (spi_slave_inst_num_t*)id;
        if (!__validate_inst_num(inst->bus_inst_num, board->spi_bus_cnt)) {
            return error(CODE_INVALID_PARAM, "invalid spi inst_num: %i", inst);
        }
        spi_bus_t *spi = board_get_spi(board, inst->bus_inst_num);
        spi_slave_t *slave;
        try_fail(spi_bus_get_slave(spi, inst->slave_inst_num, &slave));

        if (periph->impl == slave) {
            return CODE_NO_CHANGE;
        }
        
        periph->impl = slave;
        periph->stream = &spi->stream;
        periph->auto_increment = false;
    } else if (periph->type == DMA_PERIPH_SPI_MASTER) {
        inst_num_t inst = *(inst_num_t*)id;
        if (!__validate_inst_num(inst, board->spi_bus_cnt)) {
            return error(CODE_INVALID_PARAM, "invalid spi inst_num: %i", inst);
        }
        spi_bus_t *spi = board_get_spi(board, inst);

        if (periph->impl == spi) {
            return CODE_NO_CHANGE;
        }
        
        periph->impl = spi;
        periph->stream = &spi->stream;
        periph->auto_increment = false;
#endif
#if HAL_CAPS(I2C)
    } else if (periph->type == DMA_PERIPH_I2C) {
        i2c_dev_t *i2c_dev = (i2c_dev_t*)id;
        i2c_t *i2c = i2c_dev->i2c;
        if (!__validate_inst_num(i2c->inst_num, board->i2c_bus_cnt)) {
            return error(CODE_INVALID_PARAM, "invalid i2c inst_num: %i", i2c->inst_num);
        }

        if (periph->impl == i2c_dev) {
            return CODE_NO_CHANGE;
        }
        
        periph->impl = i2c_dev;
        periph->stream = &i2c_dev->stream;
        periph->auto_increment = false;
#endif
#if HAL_CAPS(ADC)
    } else if (periph->type == DMA_PERIPH_ADC) {
        inst_num_t inst = *(inst_num_t*)id;
        if (!__validate_inst_num(inst, board->adc_pin_cnt)) {
            return error(CODE_INVALID_PARAM, "invalid adc inst_num: %i", inst);
        }
        debug("fetching adc[%i] from board inst %x", inst, board);
        input_adc_t *adc = board_get_adc(board, inst);
        debug("got adc inst %x", adc);

        if (periph->impl == adc) {
            return CODE_NO_CHANGE;
        }
        
        periph->impl = adc;
        periph->stream = NULL;
        periph->auto_increment = false;
#endif
#if HAL_CAPS(PIO)
    } else if (periph->type == DMA_PERIPH_PIO) {
        // TODO: this lib shouln't be aware of pio_inst_t, would break when SEPARATE_LIBS is on...
        // pio_inst_t *pio_inst = (pio_inst_t*)id;
        // if (!__validate_inst_num(pio_inst->inst_num, board->pio_cnt)) {
        //     return error(CODE_INVALID_PARAM, "invalid pio inst_num: %i", pio_inst->inst_num);
        // }
        // periph->impl = pio_inst;
        // periph->stream = NULL;
        // periph->auto_increment = false;

        if (periph->impl == id) {
            return CODE_NO_CHANGE;
        }
        
        periph->impl = id;
        periph->stream = NULL;
        periph->auto_increment = false;
        // these will be filled in the HAL
        periph->read_addr = NULL;
        periph->write_addr = NULL;
#endif
#if HAL_CAPS(DAC)
    } else if (periph->type == DMA_PERIPH_DAC) {
        return error(CODE_UNIMPLEMENTED, "dac not implemented");
        periph->impl = NULL;
#endif
    } else {
        return error(CODE_UNIMPLEMENTED, "dma periph_type %i not implemented", periph->type);
        periph->impl = NULL;
    }

    return CODE_SUCCESS;
}

static code_t __dma_ch_reset(dma_channel_t *self) {
    validate(self != NULL);
    validate(self->status != DMA_CH_STATUS_BUSY);

    self->channel = INVALID_INST_NUM;

    __dma_periph_reset(&self->src);
    __dma_periph_reset(&self->dst);
    self->src.dir = DMA_DIR_TX;
    self->dst.dir = DMA_DIR_RX;

    self->size = DMA_WORD_SIZE_8;
    self->len = 0;
    self->impl = NULL;
    self->irq = NULL;
    self->status = DMA_CH_STATUS_INACTIVE;
}

static void __dma_ch_transfer_finished(dma_channel_t *self) {
    self->status = DMA_CH_STATUS_IDLE;
    event_emit(&self->on_finished, self, NULL);
}

static code_t __dma_ch_on_irq_transfer_finished(dma_channel_t *self) {
    __dma_ch_transfer_finished(self);
}

static code_t __dma_ch_on_manual_transfer_finished(dma_channel_t *self) {
    event_emit(&__on_dma_finished_manually, self, NULL);
    __dma_ch_transfer_finished(self);
}

WEAK code_t hal_dma_ch_init(dma_channel_t *self, code_t(*on_irq_transfer_finished)(dma_channel_t *self), event_t *on_manual_transfer_finished) {
    // TODO: pass a callback to the hal to trigger when a transfer is complete
    return CODE_SUCCESS;
}

code_t dma_ch_init(dma_channel_t *self) {
    __dma_ch_reset(self);
    event_init(&self->on_finished);
    return hal_dma_ch_init(self, __dma_ch_on_irq_transfer_finished, &__on_dma_finished_manually);
}

code_t dma_ch_activate(dma_channel_t *self, dma_periph_type_t src_type, void *src_id,
    dma_periph_type_t dst_type, void *dst_id, dma_size_t size, len_t len) {
    validatec(self != NULL, CODE_NULL_REF);
    validatecsf(self->status == DMA_CH_STATUS_INACTIVE, CODE_INVALID_STATE, "dma_ch%u is already active", self->channel);
        
    self->src.type = src_type;
    self->dst.type = dst_type;
    self->size = size;
    self->len = len;
    self->impl = NULL;

    if (src_type != DMA_PERIPH_RAM && dst_type != DMA_PERIPH_RAM) {
        return error(CODE_INVALID_PARAM, "at least src or dst must be RAM");
    }

    debug("finding src periph, type=%i, id=%i", self->src.type, *(unsigned int*)src_id);
    code_t result = __get_dma_periph(self->ctrl->board, &self->src, src_id);
    if (FAILURE) {
        return result;
    } else {
        debug("got src peripheral type=%i", self->src.type);
    }

    debug("finding dst periph, type=%i, id=%i", self->dst.type, *(unsigned int*)dst_id);
    result = __get_dma_periph(self->ctrl->board, &self->dst, dst_id);
    if (FAILURE) {
        return result;
    } else {
        debug("got dst peripheral type=%i", self->dst.type);
    }
    
    result = hal_dma_ch_activate(self);
    if (!FAILURE) {
        self->status = DMA_CH_STATUS_IDLE;
    }

    return result;
}

code_t dma_ch_deactivate(dma_channel_t *self) {
    // TODO: test this, should leave the dma in a state that it is stopped/idle
    // and can be reactivated later for something else with no leftover state
    if (dma_ch_busy(self)) {
        hal_dma_ch_stop(self);
    }
    dma_ch_release_claim(self);
    return __dma_ch_reset(self);
}

code_t dma_ch_change_src(dma_channel_t *self, dma_periph_type_t type, void *id) {
    validatecsf(self->status == DMA_CH_STATUS_IDLE, CODE_INVALID_STATE, "dma_ch%u is not idle", self->channel);
    
    dma_periph_t tmp;
    __dma_periph_reset(&tmp);
    tmp.type = type;
    // set impl so that we can detect if there is no change
    tmp.impl = self->src.impl;
    // use a temp var in case there is no change or something goes wrong so we don't touch
    // our original src until we know it was successful
    code_t result = __get_dma_periph(self->ctrl->board, &tmp, id);

    if (SUCCESS) {
        // if successful, update our src with the tmp var, otherwise we failed or had no change
        self->src = tmp;
        return hal_dma_ch_change_src(self);
    } else if (FAILURE) {
        return error(result, "dma_ch_change_src: failed to change src");
    } else {
        return result;
    }
}

code_t dma_ch_change_dst(dma_channel_t *self, dma_periph_type_t type, void *id) {
    validatecsf(self->status == DMA_CH_STATUS_IDLE, CODE_INVALID_STATE, "dma_ch%u is not idle", self->channel);
    
    dma_periph_t tmp = self->dst;
    __dma_periph_reset(&tmp);
    tmp.type = type;
    // set impl so that we can detect if there is no change
    tmp.impl = self->dst.impl;
    // use a temp var in case there is no change or something goes wrong so we don't touch
    // our original src until we know it was successful
    code_t result = __get_dma_periph(self->ctrl->board, &tmp, id);

    if (SUCCESS) {
        // if successful, update our src with the tmp var, otherwise we failed or had no change
        self->dst = tmp;
        return hal_dma_ch_change_dst(self);
    } else if (FAILURE) {
        return error(result, "dma_ch_change_dst: failed to change dst");
    } else {
        return result;
    }
}

code_t dma_ch_change_periph(dma_channel_t *self, dma_target_t target_periph, dma_periph_type_t new_type, void *new_id) {
    validatecsf(self->status == DMA_CH_STATUS_IDLE, CODE_INVALID_STATE, "dma_ch%u is not idle", self->channel);
    
    if (target_periph == DMA_TARGET_SRC) {
        return dma_ch_change_src(self, new_type, new_id);
    } else if (target_periph == DMA_TARGET_DEST) {
        return dma_ch_change_dst(self, new_type, new_id);
    } else {
        return error(CODE_INVALID_PARAM, "invalid dma_target_t: %d", target_periph);
    }
}

static code_t __verify_dma_ch_available(dma_channel_t *self) {
    if (self->channel == INVALID_INST_NUM || self->status <= DMA_CH_STATUS_INACTIVE) {
        return error(CODE_INVALID_STATE, "dma_ch%u is not initialized or activated", self->channel);
    }
    if (dma_ch_busy(self)) {
        return error(CODE_RESOURCE_UNAVAILABLE, "dma_ch%u is already busy", self->channel);
    }
    if (self->status != DMA_CH_STATUS_IDLE) {
        if (self->irq != NULL) {
            error(CODE_INVALID_STATE, "dma_ch%u->status is not idle (status=%d) but the HAL reports it is not busy. IRQ should have set status to IDLE on completion", self->channel);
        }
        self->status = DMA_CH_STATUS_IDLE;
    }
    return CODE_SUCCESS;
}

code_t dma_ch_start(dma_channel_t *self) {
    try_fail(__verify_dma_ch_available(self));

    code_t result = hal_dma_ch_start(self);

    if (!FAILURE) {
        self->status = DMA_CH_STATUS_BUSY;
    } else {
        self->status = DMA_CH_STATUS_ERROR;
    }
    return result;
}

WEAK bool hal_dma_is_ch_busy(dma_channel_t *self) {
    return self->status == DMA_CH_STATUS_BUSY;
}

bool dma_ch_busy(dma_channel_t *self) {
    bool is_busy = hal_dma_is_ch_busy(self);

    if (!is_busy && self->irq == NULL && self->status == DMA_CH_STATUS_BUSY) {
        // if not using irq, we have no event triggered when dma finishes, so we need to
        // manually clean up here and inform the HAL that the transfer is finished
        try(__dma_ch_on_manual_transfer_finished(self));
    }

    return is_busy;
}

#if OS_CAPS_AND(IO_IRQ, CORE_EVENTS)
static void __dma_irq_handler(event_args_t *eargs) {
    dma_channel_t *self = (dma_channel_t*)eargs->state;
    self->status = DMA_CH_STATUS_IDLE;
    event_emit(&self->on_finished, self, NULL);
}

WEAK code_t hal_dma_ch_irq_set_enabled(dma_channel_t *self, bool enabled, inst_num_t *out_irq_inst) {
    return CODE_UNHANDLED;
}


code_t dma_ch_irq_set_enabled(dma_channel_t *self, bool enabled) {
    try_fail(__verify_dma_ch_available(self));

    if (enabled && self->irq != NULL) {
        // irq is already set can verify if it's still viable and use it instead but we shouldn't be reaching this
        if (!self->irq->enabled) {
            try_fail(irq_enable(self->irq));
        }
        return error(CODE_ALREADY_INITIALIZED, "dma_ch%u irq_inst%u is already initialized", self->channel, self->irq->inst_num);
    } else if (!enabled && self->irq == NULL) {
        // no irq is set. can still ensure it's disabled at the hw level but we shouldn't be reaching this
        return error(CODE_NULL_REF, "dma_ch%u irq_inst is already uninitialized", self->channel);
    }

    inst_num_t irq_inst = INST_NUM_INVALID;
    code_t result = hal_dma_ch_irq_set_enabled(self, enabled, &irq_inst);

    if (FAILURE) {
        // null this in case this was set but not cleared after failure
        self->irq = NULL;
        return error(result, "hal_dma_ch_irq_set_enabled failed to set dma_ch%u irq", self->channel);
    }

    // if we've reached here but still have no irq inst set, it means the HAL doesn't 
    // support automatic irq assignment, so we will try to go through the normal board methods
    // of getting the irq, starting with the inst_num if it was provided by the HAL
    if (self->irq == NULL) {
        if (board_irq_inst_num_is_valid(self->ctrl->board, irq_inst)) {
            self->irq = board_get_irq(self->ctrl->board, irq_inst);
        }

        if (self->irq == NULL) {
            self->irq = board_get_irq_type(self->ctrl->board, IRQ_TYPE_DMA, self->channel);
        }

        if (self->irq == NULL) {
            return error(CODE_NULL_REF, "dma_ch%u irq is NULL after hal_dma_ch_irq_set_enabled returned inst_num: %d", self->channel, irq_inst);
        }
    }

    if (enabled) {
        try_fail(irq_enable(self->irq));
    } else {
        try_fail(irq_disable(self->irq));
    }
    
    if (enabled) {
        // self->irq = board_get_irq(self->ctrl->board, irq_inst);
        event_manager_set_supported_events(&self->irq->events, &SEQUENCE(&IRQ_EVENT_DMA_FINISHED));
        event_manager_subscribe(&self->irq->events, &IRQ_EVENT_DMA_FINISHED, __dma_irq_handler, self);
        // irq_enable(self->irq);
    } else {
        if (self->irq != NULL) {
            // irq_disable(self->irq);
            event_manager_unsubscribe(&self->irq->events, &IRQ_EVENT_DMA_FINISHED, __dma_irq_handler);
            event_manager_clear_supported_events(&self->irq->events);
            self->irq = NULL;
        } else {
            warn("dma_ch%u irq_inst%u is already uninitialized", self->channel, irq_inst);
        }
    }

    return result;
}

#endif

code_t dma_ch_release_claim(dma_channel_t *self) {
    return hw_claims_release(&self->ctrl->claims, self->channel);
}

float dma_ch_get_transfer_progress(dma_channel_t *self) {
    if (self->status == DMA_CH_STATUS_BUSY) {
        uint32_t remaining = hal_dma_ch_get_transfer_remaining(self);

        if (remaining > self->len) {
            error(CODE_INVALID_STATE, "dma_ch%u reported more remaining bytes than total length: %d > %d", self->channel, remaining, self->len);
            return 0.0f;
        } else if (remaining > 0) {
            return 1.0f - ((float)(self->len - remaining) / (float)self->len);
        } else {
            return 1.0f;
        }
    }
    return 0.0f;
}

__attribute__((weak)) code_t hal_dma_ch_await(dma_channel_t *self, ticks_t timeout) {
    ticks_t start = get_ticks();

    while (dma_ch_busy(self)) {
        nop();

        if (timeout > 0 && get_ticks() - start > timeout) {
            return CODE_TIMEOUT;
        }
    }
    return CODE_SUCCESS;
}

code_t dma_ch_await(dma_channel_t *self, ticks_t timeout) {
    return hal_dma_ch_await(self, timeout);
}

#endif