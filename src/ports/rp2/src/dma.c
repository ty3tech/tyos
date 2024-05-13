#include "t3/io/dma.h"
#include "hardware/dma.h"
#include "t3/hal/adc.h"
#include "t3/rp2/adc.h"
#include "t3/io/uart.h"
#include "t3/io/spi.h"
#include "hardware/uart.h"
#include "hardware/spi.h"
#include "t3/log.h"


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

static code_t __dma_periph_config(dma_periph_t *periph, int *dreq_out) {
    if (periph->type == DMA_PERIPH_RAM) {
        *dreq_out = -1;
    } else if (periph->type == DMA_PERIPH_ADC) {
        *dreq_out = DREQ_ADC;
        periph->write_addr = NULL;
        periph->read_addr = &adc_hw->fifo;
        input_adc_t *adc = (input_adc_t*)periph->impl;
        // adc_run(false);
        hal_adc_init(adc->channel);
        // debug("enabling adc fifo");
        rp2_adc_fifo_dma_enable();
        adc_run(false);
        adc_fifo_drain();
    } else if (periph->type == DMA_PERIPH_UART) {
        uart_t *uart = (uart_t*)periph->impl;
        *dreq_out = uart_get_dreq(uart->impl, periph->dir == DMA_DIR_TX);
        periph->write_addr = &uart_get_hw(uart->impl)->dr;
        periph->read_addr = periph->write_addr;
    } else if (periph->type == DMA_PERIPH_SPI) {
        spi_t *spi = (spi_t*)periph->impl;
        *dreq_out = spi_get_dreq(spi->impl, periph->dir == DMA_DIR_TX);
        periph->write_addr = &spi_get_hw(spi->impl)->dr;
        periph->read_addr = &periph->write_addr;
    } else {
        return error(CODE_UNIMPLEMENTED, "Invalid dma_periph_t: %i", periph->type);
    }

    return CODE_SUCCESS;
}


static code_t __dma_periph_pre_start(dma_periph_t *periph) {
    if (periph->type == DMA_PERIPH_RAM) {
        // debug("dma periph RAM at addr %x is ready", periph->dir == DMA_DIR_RX ? periph->write_addr : periph->read_addr);
        // TODO: anything? alloc mem or assume that is already done?
    } else if (periph->type == DMA_PERIPH_ADC) {
        adc_run(false);
        adc_fifo_drain();
    } else {
        return error(CODE_UNIMPLEMENTED, "Invalid or unimplemented dma_periph: %i", periph->type);
    }

    return CODE_SUCCESS;
}

static code_t __dma_periph_post_start(dma_periph_t *periph) {
    if (periph->type == DMA_PERIPH_RAM) {
    } else if (periph->type == DMA_PERIPH_ADC) {
        adc_run(true);
    } else {
        return error(CODE_UNIMPLEMENTED, "Invalid or unimplemented dma_periph: %i", periph->type);
    }

    return CODE_SUCCESS;
}

extern code_t hal_dma_ch_init(dma_channel_t *dma) {
    // debug("rp2 initializing dma channel %i", dma->channel);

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

    // set these again just in case they've changed
    dma->src.dir = DMA_DIR_TX;
    dma->dst.dir = DMA_DIR_RX;

    // debug("rp2 configuring dma channel %i", dma->channel);
    dma_channel_config dma_cfg = dma_channel_get_default_config(dma->channel);
    // debug("default dma channel config: %x", dma_cfg.ctrl);
    channel_config_set_transfer_data_size(&dma_cfg, __convert_dma_size(dma->size));
    channel_config_set_read_increment(&dma_cfg, dma->src.auto_increment);
    channel_config_set_write_increment(&dma_cfg, dma->dst.auto_increment);

    int src_dreq;
    int dst_dreq;
    
    try(__dma_periph_config(&dma->src, &src_dreq));
    if (src_dreq >= 0) {
        // debug("setting dreq %i for src", src_dreq);
        channel_config_set_dreq(&dma_cfg, (uint)src_dreq);
    }

    try(__dma_periph_config(&dma->dst, &dst_dreq));
    if (dst_dreq >= 0) {
        if (src_dreq >= 0) {
            warn("both periphs returned a valid dreq, [src: type=%i, dreq=%i] , [dst: type=%i, dreq=%i]",
                dma->src.type, src_dreq, dma->dst.type, dst_dreq);
        }
        // debug("setting dreq %i for dst", dst_dreq);
        channel_config_set_dreq(&dma_cfg, (uint)dst_dreq);
    }

    if (dma->src.read_addr == NULL) {
        return error(CODE_INAVLID_STATE, "dma [src: type=%i] has no read_addr", dma->src.type);
    } else if (dma->dst.write_addr == NULL) {
        return error(CODE_INAVLID_STATE, "dma [dst: type=%i] has no write_addr", dma->dst.type);
    }

    // if (dma->src.type == DMA_PERIPH_RAM) {
    //     result = __dma_periph_config(&dma->src, &dreq);
    // } else if (dma->dst.type == DMA_PERIPH_RAM) {
    //     result = __dma_periph_config(&dma->dst, &dreq);
    // } else {
    //     return error(CODE_INAVLID_ACTION, "dma transfer must be between RAM and peripheral");
    // }

    // if (result != CODE_SUCCESS) {
    //     return result;
    // }

    // channel_config_set_dreq(&dma_cfg, dreq);

    // debug("starting dma channel %i", dma->channel);
    // debug("configured dma channel config: %x", dma_cfg.ctrl);
    dma_channel_configure(dma->channel, &dma_cfg, dma->dst.write_addr, dma->src.read_addr, dma->len, false);

    dma->cfg = talloc(sizeof(dma_channel_config));
    ((dma_channel_config*)dma->cfg)->ctrl = dma_cfg.ctrl;

    return CODE_SUCCESS;
}

code_t hal_dma_ch_start(dma_channel_t *dma) {
    code_t result;

    result = __dma_periph_pre_start(&dma->dst);
    result = __dma_periph_pre_start(&dma->src);

    dma_channel_configure(dma->channel, dma->cfg, dma->dst.write_addr, dma->src.read_addr, dma->len, true);
    // dma_channel_start(dma->channel);
    // dma_channel_set_config(dma->channel, (dma_channel_config*)dma->cfg, true);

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

code_t hal_board_claim_available_dma_ch(board_t *self, inst_num_t *ch_out) {
    int result = dma_claim_unused_channel(false);
    if (result < 0) {
        return error(CODE_CLAIM_FAIL, "failed to claim any unused dma channel");
    } else {
        *ch_out = result;
    }

    return CODE_SUCCESS;
}

bool hal_dma_ch_busy(dma_channel_t *self) {
    return dma_channel_is_busy(self->channel);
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