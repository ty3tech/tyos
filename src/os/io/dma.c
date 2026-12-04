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
    } else if (periph->type == DMA_PERIPH_SPI_DEVICE) {
        spi_device_t *spi_dev = (spi_device_t*)id;
        if (spi_dev->mode == SPI_MODE_MASTER && spi_dev->master != NULL) {
            periph->type = DMA_PERIPH_SPI_MASTER;
            return __get_dma_periph(board, periph, spi_dev->master);
        } else if (spi_dev->mode == SPI_MODE_SLAVE && spi_dev->slave != NULL) {
            periph->type = DMA_PERIPH_SPI_SLAVE;
            return __get_dma_periph(board, periph, spi_dev->slave);
        } else {
            return error(CODE_INVALID_PARAM, "invalid spi_device for dma periph");
        }
    } else if (periph->type == DMA_PERIPH_SPI_SLAVE_INST_NUM) {
        spi_slave_inst_num_t *inst = (spi_slave_inst_num_t*)id;
        if (!__validate_inst_num(inst->bus_inst_num, board->spi_bus_cnt)) {
            return error(CODE_INVALID_PARAM, "invalid spi inst_num: %i", inst);
        }
        spi_bus_t *spi = board_get_spi(board, inst->bus_inst_num);
        validate_not_null(spi);
        spi_slave_t *slave;
        if (spi_bus_is_master(spi)) {
            try_fail(spi_master_get_slave(spi->local_device.master, inst->slave_inst_num, &slave));
        } else {
            return error(CODE_INVALID_STATE, "spi_bus%d is not a master", spi->inst_num);
        }
        periph->type = DMA_PERIPH_SPI_SLAVE;
        return __get_dma_periph(board, periph, slave);
    } else if (periph->type == DMA_PERIPH_SPI_SLAVE) {
        spi_slave_t *slave = (spi_slave_t*)id;
        spi_bus_t *spi = slave->bus;
        if (!__validate_inst_num(spi->inst_num, board->spi_bus_cnt)) {
            return error(CODE_INVALID_PARAM, "invalid spi inst_num: %i", spi->inst_num);
        }
        periph->stream = &spi->stream;
        periph->auto_increment = false;
        
        if (periph->impl == slave) {
            return CODE_NO_CHANGE;
        } else {
            periph->impl = slave;
        }
    } else if (periph->type == DMA_PERIPH_SPI_MASTER) {
        inst_num_t inst = *(inst_num_t*)id;
        if (!__validate_inst_num(inst, board->spi_bus_cnt)) {
            return error(CODE_INVALID_PARAM, "invalid spi inst_num: %i", inst);
        }
        spi_bus_t *spi = board_get_spi(board, inst);

        if (periph->impl == spi) {
            return CODE_NO_CHANGE;
        }
        
        periph->stream = &spi->stream;
        periph->auto_increment = false;

        if (periph->impl == spi) {
            return CODE_NO_CHANGE;
        } else {
            periph->impl = spi;
        }
#endif
#if HAL_CAPS(I2C)
    } else if (periph->type == DMA_PERIPH_I2C) {
        // id is the i2c_slave_t the data is for.
        // the data has to come from RAM, as bytes. the port may convert it before it is
        // sent (i2c_bus_dma_buf_size in t3/io/i2c.h).
        i2c_slave_t *slave = (i2c_slave_t*)id;
        i2c_bus_t *i2c = slave->bus;
        if (i2c == NULL || !__validate_inst_num(i2c->inst_num, board->i2c_bus_cnt)) {
            return error(CODE_INVALID_PARAM, "invalid i2c bus for dma periph");
        }

        if (periph->impl == slave) {
            return CODE_NO_CHANGE;
        }
        
        periph->impl = slave;
        periph->stream = &i2c->stream;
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

    __dma_periph_reset(&self->src);
    __dma_periph_reset(&self->dst);
    self->src.dir = DMA_DIR_TX;
    self->dst.dir = DMA_DIR_RX;

    self->size = DMA_WORD_SIZE_8;
    self->len = 0;

    if (self->irq != NULL) {
        warn("__dma_ch_reset: dma channel %i has an irq assigned, disabling it", self->channel);
        dma_ch_irq_disable(self);
    }
    self->status = DMA_CH_STATUS_INACTIVE;
    // this function had no return, so callers (dma_ch_deactivate, and through it
    // frame_buf_config_dma) got whatever was left in r0 as their result code
    return CODE_SUCCESS;
}

static void __dma_ch_transfer_finished(dma_channel_t *self) {
    self->status = DMA_CH_STATUS_IDLE;
    event_emit(&self->on_finished, self, NULL);
}

static code_t __dma_ch_on_irq_transfer_finished(dma_channel_t *self) {
    __dma_ch_transfer_finished(self);
    return CODE_SUCCESS;
}

static code_t __dma_ch_on_manual_transfer_finished(dma_channel_t *self) {
    event_emit(&__on_dma_finished_manually, self, NULL);
    __dma_ch_transfer_finished(self);
    return CODE_SUCCESS;
}

WEAK code_t hal_dma_ch_init(dma_channel_t *self, code_t(*on_irq_transfer_finished)(dma_channel_t *self), event_t *on_manual_transfer_finished) {
    // TODO: pass a callback to the hal to trigger when a transfer is complete
    return CODE_SUCCESS;
}

code_t dma_ch_init(dma_channel_t *self) {
    __dma_ch_reset(self);
    event_init(&self->on_finished);
    event_init(&self->on_aborted);
    return hal_dma_ch_init(self, __dma_ch_on_irq_transfer_finished, &__on_dma_finished_manually);
}

code_t dma_ch_activate(dma_channel_t *self, dma_size_t size, len_t len) {
    validatec(self != NULL, CODE_NULL_REF);
    validatecsf(self->status == DMA_CH_STATUS_INACTIVE, CODE_INVALID_STATE, "dma_ch%u is already active", self->channel);
        
    self->size = size;
    self->len = len;
    self->impl = NULL;

    code_t result = hal_dma_ch_activate(self);
    if (!FAILURE) {
        self->status = DMA_CH_STATUS_IDLE;
    }

    return result;
}

code_t dma_ch_activate_periphs(dma_channel_t *self, dma_periph_type_t src_type, void *src_id,
    dma_periph_type_t dst_type, void *dst_id, dma_size_t size, len_t len) {
    validatec(self != NULL, CODE_NULL_REF);
    validatecsf(self->status == DMA_CH_STATUS_INACTIVE, CODE_INVALID_STATE, "dma_ch%u is already active", self->channel);
    validatecsf(src_type != DMA_PERIPH_NONE && dst_type != DMA_PERIPH_NONE, CODE_INVALID_PARAM,
        "both src_type and dst_type must be valid peripheral type, got src_type=%i, dst_type=%i", src_type, dst_type);
    validatecs(src_id != NULL && dst_id != NULL, CODE_NULL_REF,
        "both src_id and dst_id must be non-null peripheral identifiers");
    validatecs(src_type == DMA_PERIPH_RAM || dst_type == DMA_PERIPH_RAM, CODE_INVALID_PARAM,
        "at least one of src_type or dst_type must be RAM");
        
    self->src.type = src_type;
    self->dst.type = dst_type;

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

    return dma_ch_activate(self, size, len);
}

WEAK code_t hal_dma_ch_release(dma_channel_t *self) {
    return CODE_SUCCESS;
}

WEAK code_t hal_dma_ch_claim(dma_channel_t *self) {
    return CODE_SUCCESS;
}

WEAK bool hal_dma_ch_is_available(dma_channel_t *self) {
    return true;
}

code_t dma_ch_abort(dma_channel_t *self) {
    validatec(self != NULL, CODE_NULL_REF);

    // ask the hardware, not self->status: status is also BUSY for a transfer that has
    // finished but whose interrupt was never handled, and that needs cleaning up too
    bool was_running = hal_dma_ch_is_busy(self);
    if (!was_running && self->status != DMA_CH_STATUS_BUSY) {
        return CODE_NO_CHANGE;
    }

    // the port stops the hardware and cleans up the peripherals, as it does on completion
    try_fail(hal_dma_ch_abort(self));
    self->status = DMA_CH_STATUS_IDLE;

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->on_aborted, self, NULL);
    // event_manager_emit(&self->events, &DMA_CH_EVENT_ABORTED, self, NULL);
#endif

    return CODE_SUCCESS;
}

code_t dma_ch_deactivate(dma_channel_t *self) {
    validatec(self != NULL, CODE_NULL_REF);

    if (self->status <= DMA_CH_STATUS_UNINITIALIZED) {
        return error(CODE_INVALID_STATE, "dma_ch%u is not initialized", self->channel);
    }

    try_fail(dma_ch_abort(self));

    // an error status is left behind by a failed start. nothing is running, so the reset
    // below is allowed to clear it.
    if (self->status == DMA_CH_STATUS_ERROR) {
        self->status = DMA_CH_STATUS_IDLE;
    }

#if OS_CAPS_AND(IO_IRQ, CORE_EVENTS)
    if (self->irq != NULL) {
        try_fail(dma_ch_irq_disable(self));
    }
#endif

    try_fail(hal_dma_ch_deactivate(self));

    // the claim is kept. see dma_ch_release.
    return __dma_ch_reset(self);
}

code_t dma_ch_release(dma_channel_t *self) {
    validatec(self != NULL, CODE_NULL_REF);

    if (self->status > DMA_CH_STATUS_INACTIVE) {
        try_fail(dma_ch_deactivate(self));
    }

    // the port's own claim first, then the framework's, so the channel is never free in
    // the framework while the SDK still thinks it is taken
    try_fail(hal_dma_ch_release(self));

    if (hw_claims_is_claimed(&self->ctrl->claims, self->channel)) {
        try_fail(hw_claims_release(&self->ctrl->claims, self->channel));
    }

    return CODE_SUCCESS;
}

static code_t __dma_ch_change_periph(dma_channel_t *self, dma_target_t target_periph, dma_periph_type_t new_type, void *new_id) {
    validatecsf(self->status >= DMA_CH_STATUS_INACTIVE && self->status <= DMA_CH_STATUS_IDLE, CODE_INVALID_STATE, "dma_ch%u must be idle or inactive to change periphs. current status=%u", self->channel, self->status);
    
    dma_periph_t tmp;
    __dma_periph_reset(&tmp);
    tmp.type = new_type;
    // set impl so that we can detect if there is no change
    tmp.impl = target_periph == DMA_TARGET_SRC ? self->src.impl : self->dst.impl;
    // use a temp var in case there is no change or something goes wrong so we don't touch
    // our original src until we know it was successful
    try_fail(__get_dma_periph(self->ctrl->board, &tmp, new_id));

    if (_os_code == CODE_NO_CHANGE) {
        // the channel already has this peripheral. tmp was never filled in (the lookup
        // returns before setting any addresses), so copying it over would wipe them.
        return CODE_NO_CHANGE;
    }

    // update our src/dest with the tmp var
    if (target_periph == DMA_TARGET_SRC) {
        self->src = tmp;
        // only need to change if dma is active, otherwise the new src will be used when activated
        if (dma_ch_is_active(self)) {
            try_fail(hal_dma_ch_change_src(self));
        }
    } else {
        self->dst = tmp;
        // only need to change if dma is active, otherwise the new dst will be used when activated
        if (dma_ch_is_active(self)) {
            try_fail(hal_dma_ch_change_dst(self));
        }
    }

    // changing a peripheral requires re-activation of the dma channel
    self->status = DMA_CH_STATUS_INACTIVE;
    return CODE_SUCCESS;
}

code_t dma_ch_change_src(dma_channel_t *self, dma_periph_type_t type, void *id) {
    return __dma_ch_change_periph(self, DMA_TARGET_SRC, type, id);
}

code_t dma_ch_change_dst(dma_channel_t *self, dma_periph_type_t type, void *id) {
    return __dma_ch_change_periph(self, DMA_TARGET_DEST, type, id);
}

code_t dma_ch_change_periph(dma_channel_t *self, dma_target_t target_periph, dma_periph_type_t new_type, void *new_id) {
    if (target_periph == DMA_TARGET_SRC) {
        return __dma_ch_change_periph(self, DMA_TARGET_SRC, new_type, new_id);
    } else if (target_periph == DMA_TARGET_DEST) {
        return __dma_ch_change_periph(self, DMA_TARGET_DEST, new_type, new_id);
    } else {
        return error(CODE_INVALID_PARAM, "invalid dma_target_t: %d", target_periph);
    }
}

code_t dma_ch_start(dma_channel_t *self) {
    if (self->channel == INVALID_INST_NUM || self->status <= DMA_CH_STATUS_INACTIVE) {
        return error(CODE_INVALID_STATE, "dma_ch%u is not initialized or activated", self->channel);
    }
    if (dma_ch_is_busy(self)) {
        return error(CODE_RESOURCE_UNAVAILABLE, "dma_ch%u is already busy", self->channel);
    }
    if (self->status != DMA_CH_STATUS_IDLE) {
        if (self->irq != NULL) {
            error(CODE_INVALID_STATE, "dma_ch%u->status is not idle (status=%d) but the HAL reports it is not busy. IRQ should have set status to IDLE on completion", self->channel);
        }
        self->status = DMA_CH_STATUS_IDLE;
    }

    code_t result = hal_dma_ch_start(self);

    if (!FAILURE) {
        self->status = DMA_CH_STATUS_BUSY;
    } else {
        self->status = DMA_CH_STATUS_ERROR;
    }
    return result;
}

WEAK bool hal_dma_ch_can_activate(dma_channel_t *self) {
    return self->status == DMA_CH_STATUS_INACTIVE && self->status < DMA_CH_STATUS_ERROR;
}

bool dma_ch_can_activate(dma_channel_t *self) {
    return hal_dma_ch_can_activate(self);
}

bool hal_dma_ch_is_active(dma_channel_t *self) {
    return self->status > DMA_CH_STATUS_INACTIVE && self->status < DMA_CH_STATUS_ERROR;
}

bool dma_ch_is_active(dma_channel_t *self) {
    return hal_dma_ch_is_active(self);
}

WEAK bool hal_dma_ch_is_busy(dma_channel_t *self) {
    return self->status >= DMA_CH_STATUS_BUSY && self->status < DMA_CH_STATUS_ERROR;
}

bool dma_ch_is_busy(dma_channel_t *self) {
    bool is_busy = hal_dma_ch_is_busy(self);

    if (!is_busy && self->irq == NULL && self->status == DMA_CH_STATUS_BUSY) {
        // if not using irq, we have no event triggered when dma finishes, so we need to
        // manually clean up here and inform the HAL that the transfer is finished
        try(__dma_ch_on_manual_transfer_finished(self));
    }

    return is_busy;
}

bool dma_ch_has_src(dma_channel_t *self) {
    return self != NULL && self->src.type != DMA_PERIPH_NONE && self->src.impl != NULL;
}

bool dma_ch_has_dest(dma_channel_t *self) {
    return self != NULL && self->dst.type != DMA_PERIPH_NONE && self->dst.impl != NULL;
}

#if OS_CAPS_AND(IO_IRQ, CORE_EVENTS)
// DMA interrupt lines are shared: a port may report several channels on one irq_t. So:
//  - each channel has its own enable (hal_dma_ch_irq_set_enabled), and dma->irq says
//    which line it is on, or NULL when its interrupt is off.
//  - the line is enabled with the first channel on it and disabled with the last.
//  - there is one event subscription per line, not per channel. the channel a completion
//    belongs to comes with the event.

// for ports that report completion through the irq's event manager. eargs->args is the
// channel that finished. (the rp2 port calls __dma_ch_on_irq_transfer_finished directly.)
static void __dma_irq_handler(event_args_t *eargs) {
    dma_channel_t *dma = (dma_channel_t *)eargs->args;
    if (dma == NULL) {
        error(CODE_NULL_REF, "dma irq event without a channel");
        return;
    }
    __dma_ch_transfer_finished(dma);
}

// how many channels have their interrupt enabled on this line
static len_t __dma_irq_user_count(dma_ctrl_t *ctrl, irq_t *irq) {
    len_t count = 0;
    for (int i = 0; i < ctrl->channel_count; i++) {
        if (ctrl->channels[i].irq == irq) {
            count++;
        }
    }
    return count;
}

WEAK code_t hal_dma_ch_get_irq_inst_num(dma_channel_t *self, inst_num_t *out_irq_inst) {
    return CODE_UNHANDLED;
}

WEAK code_t hal_dma_ch_irq_set_enabled(dma_channel_t *self, bool enabled) {
    return CODE_SUCCESS;
}

code_t dma_ch_irq_enable(dma_channel_t *self) {
    validate_not_null(self);
    validatecsf(self->status > DMA_CH_STATUS_UNINITIALIZED, CODE_INVALID_STATE, "dma_ch%u must be initialized before setting irq", self->channel);
    validatecsf(!dma_ch_is_busy(self), CODE_INVALID_STATE, "dma_ch%u must be idle before setting irq", self->channel);

    if (self->irq != NULL) {
        return CODE_NO_CHANGE;
    }

    irq_t *irq = NULL;
    inst_num_t irq_inst = INST_NUM_INVALID;
    try_fail(hal_dma_ch_get_irq_inst_num(self, &irq_inst));

    if (board_irq_inst_num_is_valid(self->ctrl->board, irq_inst)) {
        irq = board_get_irq(self->ctrl->board, irq_inst);
    }

    if (irq == NULL) {
        irq = board_get_irq_type(self->ctrl->board, IRQ_TYPE_DMA, self->channel);
    }

    if (irq == NULL) {
        return error(CODE_NULL_REF, "dma_ch%u has no irq (hal_dma_ch_get_irq_inst_num returned inst_num %d)", self->channel, irq_inst);
    }

    // the line, if this is the first channel on it
    bool first_user = __dma_irq_user_count(self->ctrl, irq) == 0;
    if (first_user && !irq->enabled) {
        try_fail(irq_enable(irq));
        event_manager_set_supported_events(&irq->events, &SEQUENCE(&IRQ_EVENT_DMA_FINISHED));
        event_manager_subscribe(&irq->events, &IRQ_EVENT_DMA_FINISHED, __dma_irq_handler, self->ctrl);
    }

    // then this channel on the line
    self->irq = irq;
    if_not_try(hal_dma_ch_irq_set_enabled(self, true)) {
        code_t result = _os_code;
        self->irq = NULL;
        if (first_user) {
            event_manager_unsubscribe(&irq->events, &IRQ_EVENT_DMA_FINISHED, __dma_irq_handler);
            event_manager_clear_supported_events(&irq->events);
            try(irq_disable(irq));
        }
        return error(result, "dma_ch%u: failed to enable its interrupt", self->channel);
    }

    return CODE_SUCCESS;
}

code_t dma_ch_irq_disable(dma_channel_t *self) {
    validate_not_null(self);
    validatecsf(self->status > DMA_CH_STATUS_UNINITIALIZED, CODE_INVALID_STATE, "dma_ch%u must be initialized before setting irq", self->channel);
    validatecsf(!dma_ch_is_busy(self), CODE_INVALID_STATE, "dma_ch%u must be idle before setting irq", self->channel);

    if (self->irq == NULL) {
        return CODE_NO_CHANGE;
    }

    irq_t *irq = self->irq;

    // this channel first, so that it can't raise the line again while it is going down
    try_fail(hal_dma_ch_irq_set_enabled(self, false));
    self->irq = NULL;

    // then the line, if no other channel is still on it
    if (__dma_irq_user_count(self->ctrl, irq) == 0 && irq->enabled) {
        event_manager_unsubscribe(&irq->events, &IRQ_EVENT_DMA_FINISHED, __dma_irq_handler);
        event_manager_clear_supported_events(&irq->events);
        try_fail(irq_disable(irq));
    }

    return CODE_SUCCESS;
}

code_t dma_ch_irq_set_enabled(dma_channel_t *self, bool enabled) {
    if (enabled) {
        return dma_ch_irq_enable(self);
    } else {
        return dma_ch_irq_disable(self);
    }}

#endif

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

    while (dma_ch_is_busy(self)) {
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