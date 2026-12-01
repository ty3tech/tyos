#include "t3/rp2/dma.h"
#include "t3/hal/adc.h"
#include "t3/rp2/adc.h"
#include "t3/io/uart.h"
#include "t3/io/spi.h"

#include "t3/core/log.h"
#include "t3/sys/kernel.h"


#if HAL_CAPS(DMA)

#include "hardware/dma.h"

#if OS_CAPS(IO_SPI)
#include "hardware/spi.h"
#endif
#if OS_CAPS(IO_I2C)
#include "hardware/i2c.h"
#endif
#if OS_CAPS(IO_UART)
#include "hardware/uart.h"
#endif
#if HAL_CAPS(PIO)
#include "t3/rp2/pio.h"
#endif

volatile static void __dma_irq0_handler();
volatile static void __dma_irq1_handler();
volatile static void __dma_irq2_handler();
volatile static void __dma_irq3_handler();


#define PRE_ALLOC_DMA_CHANNELS 1
#define DREQ_INVALID -1

#define DMA_CH_IRQN(channel) \
(channel % NUM_DMA_IRQS)

#define DMA_IRQ_INST_TO_DMA_CH(_irq_inst_num) \
    ((inst_num_t)(_irq_inst_num - DMA_IRQ_0))


// rp2040 has 2 DMA IRQs
// rp2350 has 4 DMA IRQs
#if NUM_DMA_IRQS == 2
#define DMA_CH_IRQ_INST(channel) \
(channel % NUM_DMA_IRQS == 0 ? DMA_IRQ_0 : DMA_IRQ_1)
#elif NUM_DMA_IRQS == 4
#define DMA_CH_IRQ_INST(channel) \
(channel % NUM_DMA_IRQS == 0 ? DMA_IRQ_0 : \
    (channel % NUM_DMA_IRQS == 1 ? DMA_IRQ_1 : \
    (channel % NUM_DMA_IRQS == 2 ? DMA_IRQ_2 : \
    (channel % NUM_DMA_IRQS == 3 ? DMA_IRQ_3 : INST_NUM_INVALID))))
#endif

#if NUM_DMA_IRQS == 2
#define DMA_IRQN_HANDLER(_dma_ch_num) \
(_dma_ch_num == 0 ? __dma_irq0_handler : __dma_irq1_handler)
#elif NUM_DMA_IRQS == 4
#define DMA_IRQN_HANDLER(_dma_ch_num) \
(_dma_ch_num == 0 ? __dma_irq0_handler : \
    (_dma_ch_num == 1 ? __dma_irq1_handler : \
    (_dma_ch_num == 2 ? __dma_irq2_handler :\
    (_dma_ch_num == 3?  __dma_irq3_handler : NULL))))
#endif

typedef struct {
    dma_channel_t *dma;
    int64_t src_dreq;
    int64_t dst_dreq;
    uint irqn;
    dma_channel_config hw_cfg;
} rp2_dma_channel_t;

#if PRE_ALLOC_DMA_CHANNELS
static rp2_dma_channel_t __rp2_dma_channels[NUM_DMA_CHANNELS];
#endif

static enum dma_channel_transfer_size __convert_dma_size(dma_size_t size) {
    switch (size) {
        case DMA_WORD_SIZE_8:
            return DMA_SIZE_8;
        case DMA_WORD_SIZE_16:
            return DMA_SIZE_16;
        case DMA_WORD_SIZE_32:
            return DMA_SIZE_32;
        default:
            warn("Invalid dma_size_t: %i", size);
            return DMA_SIZE_8;
    }
}

static code_t __dma_periph_config(dma_channel_t *dma, dma_periph_t *periph, int64_t *dreq_out) {
    // TODO: should we auto-fix the periph's here?
    if (periph->type == DMA_PERIPH_SPI_SLAVE_INST_NUM) {
        return error(CODE_INVALID_PARAM, "DMA_PERIPH_SPI_SLAVE_INST_NUM is not a valid peripheral type for dma_periph_config, it is only used as an intermediate type in dma_ch_activate_periphs to convert from an inst_num to a spi_slave pointer. The peripheral type should be DMA_PERIPH_SPI_SLAVE by the time it reaches dma_periph_config");
    } else if (periph->type == DMA_PERIPH_SPI_DEVICE) {
        return error(CODE_INVALID_PARAM, "DMA_PERIPH_SPI_DEVICE is not a valid peripheral type for dma_periph_config, it is only used as an intermediate type in dma_ch_activate_periphs to convert from a spi_device pointer to either a DMA_PERIPH_SPI_MASTER or DMA_PERIPH_SPI_SLAVE depending on the mode of the spi_device. The peripheral type should be DMA_PERIPH_SPI_MASTER or DMA_PERIPH_SPI_SLAVE by the time it reaches dma_periph_config");
    }
    
    if (periph->type == DMA_PERIPH_RAM) {
        *dreq_out = -1;
        // read/write address should already be set by the os code (dma_ch_activate_periphs)
#if OS_CAPS(IO_ADC)
    } else if (periph->type == DMA_PERIPH_ADC) {
        *dreq_out = DREQ_ADC;
        periph->write_addr = NULL;
        periph->read_addr = &adc_hw->fifo;
        input_adc_t *adc = (input_adc_t*)periph->impl;
        // adc_run(false);
        hal_adc_select(adc->channel);
        // debug("enabling adc fifo");
        rp2_adc_fifo_dma_enable();
        adc_run(false);
        adc_fifo_drain();
#endif
#if OS_CAPS(IO_UART)
    } else if (periph->type == DMA_PERIPH_UART) {
        uart_t *uart = (uart_t*)periph->impl;
        // WARNING: IN THESE xxxx_get_dreq FUNCTIONS, IS_TX IS ACTUALLY THE RX OF THE DMA, AND VICE-VERSA
        // IF THEY SEEM BACKWARDS, IT'S BECAUSE THEY INTENTIONALLY ARE
        *dreq_out = uart_get_dreq(uart->impl, periph->dir == DMA_DIR_RX);
        periph->write_addr = &uart_get_hw(uart->impl)->dr;
        periph->read_addr = periph->write_addr;
#endif
#if OS_CAPS(IO_SPI)
    } else if (periph->type == DMA_PERIPH_SPI_SLAVE) {
        spi_slave_t *slave = (spi_slave_t*)periph->impl;
        spi_bus_t *spi = slave->bus;
        // TODO: is changing the config here necessary?
        slave->config.data_bits = SERIAL_DATABITS_8; // (uint8_t)dma->size;
        slave->config.phase = SERIAL_PHASE_0;
        slave->config.polarity = SERIAL_POLARITY_0;
        spi_bus_configure(spi, &slave->config);
        // WARNING: IN THESE xxxx_get_dreq FUNCTIONS, IS_TX IS ACTUALLY THE RX OF THE DMA, AND VICE-VERSA
        // IF THEY SEEM BACKWARDS, IT'S BECAUSE THEY INTENTIONALLY ARE
        *dreq_out = spi_get_dreq(spi->impl, periph->dir == DMA_DIR_RX);
        periph->write_addr = &spi_get_hw(spi->impl)->dr;
        periph->read_addr = periph->write_addr;
        periph->auto_increment = false;
    } else if (periph->type == DMA_PERIPH_SPI_MASTER) {
        // TODO: direction spi_slave -> spi_master... needs testing, is not fully implemented
        spi_bus_t *spi = (spi_bus_t*)periph->impl;
        *dreq_out = spi_get_dreq(spi->impl, periph->dir == DMA_DIR_RX);
        periph->write_addr = &spi_get_hw(spi->impl)->dr;
        periph->read_addr = periph->write_addr;
        periph->auto_increment = false;
        // TODO: anything else?
#endif
#if OS_CAPS(IO_I2C)
    } else if (periph->type == DMA_PERIPH_I2C) {
        i2c_dev_t *i2c_dev = (i2c_dev_t*)periph->impl;
        i2c_t *i2c = i2c_dev->i2c;
        // WARNING: IN THESE xxxx_get_dreq FUNCTIONS, IS_TX IS ACTUALLY THE RX OF THE DMA, AND VICE-VERSA
        // IF THEY SEEM BACKWARDS, IT'S BECAUSE THEY INTENTIONALLY ARE
        *dreq_out = i2c_get_dreq(i2c->impl, periph->dir == DMA_DIR_RX);
        periph->write_addr = &i2c_get_hw(i2c->impl)->data_cmd;
        periph->read_addr = periph->write_addr;
#endif
#if HAL_CAPS(PIO)
    } else if (periph->type == DMA_PERIPH_PIO) {
        pio_inst_t *pio_inst = (pio_inst_t*)periph->impl;
        *dreq_out = pio_get_dreq(pio_inst->pio, pio_inst->sm_inst_num, periph->dir == DMA_DIR_RX);
        periph->write_addr = &pio_inst->pio->txf[pio_inst->sm_inst_num];
        periph->read_addr = (volatile void*)&pio_inst->pio->rxf[pio_inst->sm_inst_num];
        periph->auto_increment = false;
#endif
    } else {
        return error(CODE_UNIMPLEMENTED, "Invalid dma_periph_t: %i", periph->type);
    }

    return CODE_SUCCESS;
}

static code_t __dma_periph_pre_start(dma_periph_t *periph) {
    if (periph->type == DMA_PERIPH_RAM) {
        // debug("dma periph RAM at addr %x is ready", periph->dir == DMA_DIR_RX ? periph->write_addr : periph->read_addr);
        // TODO: anything? alloc mem or assume that is already done?
#if OS_CAPS(IO_ADC)
    } else if (periph->type == DMA_PERIPH_ADC) {
        adc_run(false);
        adc_fifo_drain();
#endif
#if OS_CAPS(IO_SPI)
    } else if (periph->type == DMA_PERIPH_SPI_SLAVE) {
        // through the SPI layer, not the pin: it configures the bus for this slave
        // if it isn't the master's target, and refuses on a bus we are not master of
        spi_slave_t *slave = (spi_slave_t *)periph->impl;
        if (slave->cs != NULL) {
            try_fail(spi_slave_select(slave, true, false));
        }
    } else if (periph->type == DMA_PERIPH_SPI_MASTER) {
        spi_bus_t *spi = (spi_bus_t *)periph->impl;
        // TODO: anything?
#endif
#if OS_CAPS(IO_I2C)
    } else if (periph->type == DMA_PERIPH_I2C) {
        // TODO: anything?
#endif
#if HAL_CAPS(PIO)
    } else if (periph->type == DMA_PERIPH_PIO) {
        // TODO: anything?
#endif
    } else {
        return error(CODE_UNIMPLEMENTED, "Invalid or unimplemented dma_periph: %i", periph->type);
    }

    return CODE_SUCCESS;
}

static code_t __dma_periph_post_start(dma_periph_t *periph) {
    if (periph->type == DMA_PERIPH_RAM) {
        // TODO: anything?
#if OS_CAPS(IO_ADC)
    } else if (periph->type == DMA_PERIPH_ADC) {
        adc_run(true);
#endif
#if OS_CAPS(IO_SPI)
    } else if (periph->type == DMA_PERIPH_SPI_SLAVE) {
        // TODO: anything?
    } else if (periph->type == DMA_PERIPH_SPI_MASTER) {
        // TODO: anything?
#endif
#if OS_CAPS(IO_I2C)
    } else if (periph->type == DMA_PERIPH_I2C) {
        // TODO: anything?
#endif
#if HAL_CAPS(PIO)
    } else if (periph->type == DMA_PERIPH_PIO) {
        // TODO: anything?
#endif
    } else {
        return error(CODE_UNIMPLEMENTED, "Invalid or unimplemented dma_periph: %i", periph->type);
    }

    return CODE_SUCCESS;
}

static code_t __dma_periph_finish(dma_periph_t *periph) {
    if (periph->type == DMA_PERIPH_RAM) {
        // TODO: anything?
#if OS_CAPS(IO_ADC)
    } else if (periph->type == DMA_PERIPH_ADC) {
        adc_run(false);
        adc_fifo_drain();
#endif
#if OS_CAPS(IO_SPI)
    } else if (periph->type == DMA_PERIPH_SPI_SLAVE) {
        // TODO: anything?
    } else if (periph->type == DMA_PERIPH_SPI_MASTER) {
        // TODO: anything?
#endif
#if OS_CAPS(IO_I2C)
    } else if (periph->type == DMA_PERIPH_I2C) {
        // TODO: anything?
#endif
#if HAL_CAPS(PIO)
    } else if (periph->type == DMA_PERIPH_PIO) {
        // TODO: anything?
#endif
    } else {
        return error(CODE_UNIMPLEMENTED, "Invalid or unimplemented dma_periph: %i", periph->type);
    }

    return CODE_SUCCESS;
}

code_t __hal_dma_ch_update_periph(dma_channel_t *dma, dma_target_t periph_target) {
    validate(dma != NULL);
    validate(dma->impl != NULL);
    rp2_dma_channel_t *rp2_dma = dma->impl;

    if (dma_ch_is_busy(dma)) {
        return error(CODE_INVALID_STATE, "dma channel %i is busy, cannot change src", dma->channel);
    }

    dma_periph_t *periph = (periph_target == DMA_TARGET_SRC) ? &dma->src : &dma->dst;
    int64_t *dreq_out = (periph_target == DMA_TARGET_SRC) ? &rp2_dma->src_dreq : &rp2_dma->dst_dreq;
    periph->dir = (periph_target == DMA_TARGET_SRC) ? DMA_DIR_TX : DMA_DIR_RX;

    dma_periph_t *other_periph = (periph_target == DMA_TARGET_SRC) ? &dma->dst : &dma->src;
    int64_t *other_dreq = (periph_target == DMA_TARGET_SRC) ? &rp2_dma->dst_dreq : &rp2_dma->src_dreq;

    try(__dma_periph_config(dma, periph, dreq_out));
    if (*dreq_out >= 0) {
        if (*other_dreq >= 0) {
            warn("both periphs returned a valid dreq, [src: type=%i, dreq=%i] , [dst: type=%i, dreq=%i]",
                dma->src.type, *dreq_out, dma->dst.type, *other_dreq);
        }
        // debug("setting dreq %i for src", src_dreq);
        channel_config_set_dreq(&rp2_dma->hw_cfg, (uint)*dreq_out);
    }

    if (periph_target == DMA_TARGET_SRC) {
        channel_config_set_read_increment(&rp2_dma->hw_cfg, dma->src.auto_increment);
        if (dma->src.read_addr == NULL) {
            return error(CODE_INVALID_STATE, "dma [src: type=%i] has no read_addr", dma->src.type);
        }
    } else {
        channel_config_set_write_increment(&rp2_dma->hw_cfg, dma->dst.auto_increment);
        if (dma->dst.write_addr == NULL) {
            return error(CODE_INVALID_STATE, "dma [dst: type=%i] has no write_addr", dma->dst.type);
        }
    }

    return CODE_SUCCESS;
}

code_t hal_dma_ch_change_src(dma_channel_t *dma) {
    return __hal_dma_ch_update_periph(dma, DMA_TARGET_SRC);
}

code_t hal_dma_ch_change_dst(dma_channel_t *dma) {
    return __hal_dma_ch_update_periph(dma, DMA_TARGET_DEST);
}

static void __rp2_dma_ch_reset(rp2_dma_channel_t *rp2_dma, dma_channel_t *dma) {
    rp2_dma->src_dreq = DREQ_INVALID;
    rp2_dma->dst_dreq = DREQ_INVALID;
    rp2_dma->dma = dma;
    rp2_dma->hw_cfg = dma_channel_get_default_config(dma->channel);
}

code_t hal_dma_ch_activate(dma_channel_t *dma) {
    if (dma->channel == INVALID_INST_NUM) {
        int result = dma_claim_unused_channel(false);
        if (result < 0) {
            return error(CODE_CLAIM_FAIL, "failed to claim any unused dma channel");
        } else {
            dma->channel = result;
        }
    } else {
        if (!dma_channel_is_claimed(dma->channel)) {
            warn("dma channel %i is not yet claimed, attempting to claim now", dma->channel);
            dma_channel_claim(dma->channel);
        }
    }

    if (dma->impl == NULL) {
#if PRE_ALLOC_DMA_CHANNELS
        dma->impl = &__rp2_dma_channels[dma->channel];
#else
        dma->impl = mem->alloc(sizeof(rp2_dma_channel_t));
#endif
    }
    
    rp2_dma_channel_t *rp2_dma = dma->impl;
    __rp2_dma_ch_reset(rp2_dma, dma);

    // set these again just in case they've changed
    dma->src.dir = DMA_DIR_TX;
    dma->dst.dir = DMA_DIR_RX;

    // TODO: can we call __hal_dma_ch_update_periph here twice instead of duplicating code?
    
    try(__dma_periph_config(dma, &dma->src, &rp2_dma->src_dreq));
    if (rp2_dma->src_dreq >= 0) {
        // debug("setting dreq %i for src", src_dreq);
        channel_config_set_dreq(&rp2_dma->hw_cfg, rp2_dma->src_dreq);
    }

    try(__dma_periph_config(dma, &dma->dst, &rp2_dma->dst_dreq));
    if (rp2_dma->dst_dreq >= 0) {
        if (rp2_dma->src_dreq >= 0) {
            warn("both periphs returned a valid dreq, [src: type=%i, dreq=%i] , [dst: type=%i, dreq=%i]",
                dma->src.type, rp2_dma->src_dreq, dma->dst.type, rp2_dma->dst_dreq);
        }
        // debug("setting dreq %i for dst", dst_dreq);
        channel_config_set_dreq(&rp2_dma->hw_cfg, rp2_dma->dst_dreq);
    }

    // debug("rp2 configuring dma channel %i", dma->channel);
    // debug("default dma channel config: %x", dma_cfg.ctrl);
    channel_config_set_transfer_data_size(&rp2_dma->hw_cfg, __convert_dma_size(dma->size));
    channel_config_set_read_increment(&rp2_dma->hw_cfg, dma->src.auto_increment);
    channel_config_set_write_increment(&rp2_dma->hw_cfg, dma->dst.auto_increment);

    
    if (dma->src.read_addr == NULL) {
        return error(CODE_INVALID_STATE, "dma [src: type=%i] has no read_addr", dma->src.type);
    } else if (dma->dst.write_addr == NULL) {
        return error(CODE_INVALID_STATE, "dma [dst: type=%i] has no write_addr", dma->dst.type);
    }

    // dma->cfg = mem->alloc(sizeof(dma_channel_config));
    // ((dma_channel_config*)dma->cfg)->ctrl = dma_cfg.ctrl;

    // debug("starting dma channel %i", dma->channel);
    // debug("configured dma channel config: %x", dma_cfg.ctrl);
    // dma_channel_configure(dma->channel, dma->cfg, dma->dst.write_addr, dma->src.read_addr, dma->len, false);


    return CODE_SUCCESS;
}

code_t hal_dma_ch_start(dma_channel_t *dma) {
    rp2_dma_channel_t *rp2_dma = dma->impl;
    code_t result;

    // a peripheral that can't be made ready (an SPI slave that can't be selected, say)
    // stops the transfer before any data moves
    try_fail(__dma_periph_pre_start(&dma->dst));
    try_fail(__dma_periph_pre_start(&dma->src));

    // configure here instead of init to reset read/write addresses each time start is called
    dma_channel_configure(dma->channel, &rp2_dma->hw_cfg, dma->dst.write_addr, dma->src.read_addr, dma->len, true);

    // dma_channel_start(dma->channel);


    result = __dma_periph_post_start(&dma->dst);
    result = __dma_periph_post_start(&dma->src);

    // debug("starting DMA dst periph, type=%i", dma->dst.type);
    // result = __dma_periph_start(&dma->dst);
    // if (result != CODE_SUCCESS) return result;
    
    // // debug("starting DMA src periph, type=%i", dma->src.type);
    // result = __dma_periph_start(&dma->src);
    // if (result != CODE_SUCCESS) return result;

    
    return CODE_SUCCESS;
}

// what each peripheral needs once a transfer is over, whether it finished or was aborted
static void __dma_periph_finished(dma_periph_t *self) {
#if HAL_CAPS(SPI)
    // the type is DMA_PERIPH_SPI_SLAVE by the time a transfer runs (io/dma.c resolves
    // SPI_DEVICE and SPI_SLAVE_INST_NUM to it), and that is what __dma_periph_pre_start
    // selects on. this used to test for SPI_SLAVE_INST_NUM, so CS was never released.
    if (self->type == DMA_PERIPH_SPI_SLAVE) {
        if (self->impl == NULL) {
            error(CODE_NULL_REF, "__dma_periph_finished: DMA SPI slave peripheral is not initialized");
        } else {
            spi_slave_t *slave = (spi_slave_t*)self->impl;
            if (slave->cs != NULL) {
                // the DMA is done when the last byte is in the SPI's FIFO, not when it is
                // on the wire: up to 8 bytes are still to be shifted out. releasing CS
                // now would cut them off, so wait for the bus to go idle (8 bytes is
                // about 2 us at 37.5 MHz and 70 us at 1 MHz).
                if (self->dir == DMA_DIR_RX && slave->bus != NULL && slave->bus->impl != NULL) {
                    while (spi_is_busy((spi_inst_t*)slave->bus->impl)) {
                        tight_loop_contents();
                    }
                }
                try(spi_slave_select(slave, false, false));
            }
        }
    }
#endif
#if HAL_CAPS(ADC)
    if (self->type == DMA_PERIPH_ADC) {
        adc_run(false);
        adc_fifo_drain();
    }
#endif
}

static void __dma_transfer_finished(dma_channel_t *dma) {
    __dma_periph_finished(&dma->src);
    __dma_periph_finished(&dma->dst);
}

code_t hal_dma_ch_abort(dma_channel_t *dma) {
    // on the RP2040 an abort can raise a completion interrupt for a transfer that did not
    // complete (see the SDK's note on dma_channel_abort). mask this channel on every DMA
    // interrupt line around the abort and drop anything it latched. harmless on the RP2350.
    uint32_t inte[NUM_DMA_IRQS];
    for (uint i = 0; i < NUM_DMA_IRQS; i++) {
        inte[i] = dma_hw->irq_ctrl[i].inte & (1u << dma->channel);
        dma_irqn_set_channel_enabled(i, dma->channel, false);
    }

    dma_channel_abort(dma->channel);

    for (uint i = 0; i < NUM_DMA_IRQS; i++) {
        dma_irqn_acknowledge_channel(i, dma->channel);
        if (inte[i]) {
            dma_irqn_set_channel_enabled(i, dma->channel, true);
        }
    }

    // the same clean-up as a transfer that ran to the end: an SPI slave's CS is released
    // here, after the bytes already in the SPI's FIFO have gone out
    __dma_transfer_finished(dma);

    return CODE_SUCCESS;
}

code_t hal_dma_ch_deactivate(dma_channel_t *dma) {
    // nothing to undo in the hardware: hal_dma_ch_activate only builds a config, and
    // hal_dma_ch_start writes it to the channel each time. the SDK claim is kept, like
    // the framework's. see hal_dma_ch_release.
    return CODE_SUCCESS;
}

code_t hal_dma_ch_release(dma_channel_t *dma) {
    if (dma_channel_is_claimed(dma->channel)) {
        dma_channel_unclaim(dma->channel);
    }
    return CODE_SUCCESS;
}

code_t hal_dma_deinit(dma_channel_t *dma) {
    // TODO: reset everything to default state
    
    return CODE_UNIMPLEMENTED;
}

code_t hal_board_claim_available_dma_ch(board_t *self, inst_num_t *ch_out) {
    int result = dma_claim_unused_channel(false);
    if (result < 0) {
        return error(CODE_CLAIM_FAIL, "failed to claim any unused dma channel");
    } else {
        *ch_out = result;
    }

    return CODE_SUCCESS;
}

bool hal_dma_ch_is_busy(dma_channel_t *self) {
    return dma_channel_is_busy(self->channel);
}

uint32_t hal_dma_ch_get_transfer_remaining(dma_channel_t *self) {
    if (self->len == 0) {
        return 0;
    }
    uint32_t trans_cnt = 0;
    mem->cpy(&trans_cnt, (ptr_t)&dma_hw->ch[self->channel].al2_transfer_count, 4);
    return trans_cnt;
}

code_t hal_dma_ch_await(dma_channel_t *self, ticks_t timeout) {
    if (timeout == 0) {
        dma_channel_wait_for_finish_blocking(self->channel);
        return CODE_SUCCESS;
    } else {
        ticks_t start = get_ticks();
        code_t result = CODE_SUCCESS;
        while (dma_channel_is_busy(self->channel)) {
            tight_loop_contents();
            if (timeout > 0 && get_ticks() - start > timeout) {
                result = CODE_TIMEOUT;
                break;
            }
        }
        __compiler_memory_barrier();
        return result;
    }
}


#if OS_CAPS(IO_IRQ)

// TODO: the os should pass in an "on_finished_callback" to the hal to call when the dma is finished
// TODO: need an update function to manually determine if the dma is finished when IRQ is not used
static code_t(*__on_irq_transfer_finished)(dma_channel_t *self) = NULL;
static event_t *__on_manual_transfer_finished = NULL;

volatile static void __dma_irq_handler(uint8_t irqn) {
    irq_t *irq = NULL;

    for (int ch = 0; ch < sys.board->dma.channel_count; ch++) {
        if (dma_irqn_get_channel_status(irqn, ch)) {
            dma_irqn_acknowledge_channel(irqn, ch);

            dma_channel_t *dma = &sys.board->dma.channels[ch];
            irq = dma->irq;
            irq_begin_active(irq);
            dma->status = DMA_CH_STATUS_IDLE;

            __dma_transfer_finished(dma);

            // this is called in the base io/dma code i think the intent was
            // to relieve the hal layer from having to implement this 
            // but maybe it's confusing and too easy to double fire it?
// #if OS_CAPS(CORE_EVENTS)
//             event_emit(&dma->on_finished, dma, NULL);
// #endif

            if (__on_irq_transfer_finished != NULL) {
                // call back to parent code to inform it that the transfer is finished
                __on_irq_transfer_finished(dma);
            } else {
                if (sys.board->dma.channels[ch].irq != NULL) {
                    event_manager_emit(&sys.board->dma.channels[ch].irq->events, &IRQ_EVENT_DMA_FINISHED, 
                        dma->irq, dma);
                } else {
                    error(CODE_NULL_REF, "dma channel %i has no irq callback", ch);
                }
            }
            
            goto cleanup; // assumes there is only 1 event per channel per irqn
        }
    }

    // if we reach here we didn't find a channel resonsible for the irq event...
    error(CODE_NULL_REF, "unable to ack dma_irqn%u, no dma channel claimed status", irqn);

cleanup:
    if (irq != NULL) {
        irq_end_active(irq);
    }
}

volatile static void __dma_irq0_handler() {
    __dma_irq_handler(0);
}

volatile static void __dma_irq1_handler() {
    __dma_irq_handler(1);
}

#if NUM_DMA_IRQS == 4
volatile static void __dma_irq2_handler() {
    __dma_irq_handler(2);
}

volatile static void __dma_irq3_handler() {
    __dma_irq_handler(3);
}
#endif


code_t hal_dma_ch_get_irq_inst_num(dma_channel_t *self, inst_num_t *out_irq_inst) {
    validatec(self != NULL && out_irq_inst != NULL, CODE_NULL_REF);
    
    if (self->irq == NULL) {
        // uint irqn = DMA_CH_IRQN(self->channel);
        // if (out_irq_inst == NULL) {
        //     inst_num_t tmp;
        //     out_irq_inst = &tmp;
        // }
        inst_num_t inst_num = DMA_CH_IRQ_INST(self->channel);

        if (!board_irq_inst_num_is_valid(self->ctrl->board, inst_num)) {
            return error(CODE_INVALID_INST, "hal_dma_ch_get_irq_inst_num: invalid irq inst %i for dma channel %i", 
                inst_num, self->channel);
        }
        
        // if we simply send the inst_num back to the io lib, it will call hal_irq_enable
        // which will result in irq calling into rp2_dma_ch_irq_set_enabled().
        // it may seem redundant, but this keeps the irq code in control of enabling/disabling the irq
        // and keeps the hal dma code from having to know about the irq manager as much as possible
        // so we just return the inst_num and let the io lib handle the rest
        *out_irq_inst = inst_num;

        return CODE_SUCCESS;
        
        // self->irq = board_get_irq(board_get_local(), inst_num);

        // if (self->irq == NULL) {
        //     return error(CODE_INVALID_INST, "hal_dma_ch_get_irq_inst_num: failed to get IRQ for inst %i", *out_irq_inst);
        // }
    } else {
        return error(CODE_INVALID_STATE, "hal_dma_ch_get_irq_inst_num: dma channel %i already has an irq assigned to it", self->channel);
    }

    // if (self->irq != NULL) {
    //     // set the handler since the io lib can't know about it, otherwise we will set
    //     // it inside rp2_dma_ch_irq_set_enabled when the irq is enabled
    //     try_fail(irq_set_handler(self->irq, enabled ? DMA_IRQN_HANDLER(self->channel) : NULL));
    // }

    // if (enabled) {
    //     return irq_enable(self->irq);
    // } else {
    //     return irq_disable(self->irq);
    // }

    // return CODE_UNHANDLED; // force the io lib to enable irq normally
    
    // dma_irqn_set_channel_enabled(irqn, self->channel, enabled);
    // irq_set_exclusive_handler(*out_irq_inst, enabled ? DMA_IRQN_HANDLER(irqn) : NULL);
    // irq_set_enabled(*out_irq_inst, enabled);

    // return CODE_SUCCESS;
}

code_t rp2_dma_ch_irq_set_enabled(irq_t *irq, bool enabled, inst_num_t *out_dma_inst) {
    // TODO: this path is from the irq manager, not the dma channel
    // not sure if this routce can/should be supported? or if it should be handled in the dma channel
    inst_num_t dma_inst = DMA_IRQ_INST_TO_DMA_CH(irq->inst_num);
    dma_channel_t *dma = board_get_dma_ch(board_get_local(), dma_inst);

    if (dma == NULL) {
        return error(CODE_INVALID_INST, "hal_irq_enable: failed to get DMA channel for irq %i", irq->inst_num);
    }

    if (dma->irq != irq) {
        return error(CODE_INVALID_STATE, "hal_irq_enable: dma channel %i is not assigned to irq %i", 
            dma->channel, irq->inst_num);
    }

    if (out_dma_inst != NULL) {
        *out_dma_inst = dma_inst;
    }

    if (dma->irq->handler == NULL) {
        // warn("dma channel %i irq handler is NULL, setting it now", dma->channel);
        void (*handler)(void) = enabled ? DMA_IRQN_HANDLER(dma->channel) : NULL;

        if (enabled && handler == NULL) {
            return error(CODE_INVALID_STATE, "hal_irq_enable: failed to get handler for dma channel %i", dma->channel);
        }
        
        try_fail(irq_set_handler(dma->irq, handler));
    }

    uint irqn = DMA_CH_IRQN(dma->channel);

    // IMPORTANT: the irq_index here is NOT the same as the irq inst_num...
    // irq_index is 0 for DMA_IRQ_0, 1 for DMA_IRQ_1, etc., it doesn't care the
    // irq inst_num, just which irq it is in the sequence of dma irqs
    dma_irqn_set_channel_enabled(irqn, dma->channel, enabled);
    
    return CODE_SUCCESS;
}

static void __on_dma_finished_manually(event_args_t *eargs) {
    dma_channel_t *self = (dma_channel_t*)eargs->sender;
    __dma_transfer_finished(self);
}

code_t hal_dma_ch_init(dma_channel_t *self, code_t(*on_irq_transfer_finished)(dma_channel_t *self), 
    event_t *on_manual_transfer_finished) {
    __on_irq_transfer_finished = on_irq_transfer_finished;
    __on_manual_transfer_finished = on_manual_transfer_finished;

#if PRE_ALLOC_DMA_CHANNELS
        self->impl = &__rp2_dma_channels[self->channel];
#endif
    
#if OS_CAPS(CORE_EVENTS)
    event_subscribe(__on_manual_transfer_finished, __on_dma_finished_manually, self);
#endif

    return CODE_SUCCESS;
}

#endif

#endif