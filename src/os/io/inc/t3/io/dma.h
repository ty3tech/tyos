#pragma once


#include "t3/io/board.h"
#include "t3/hal/dma.h"


#if HAL_CAPS(DMA)

code_t dma_ch_init(dma_channel_t *self);
code_t dma_ch_activate(dma_channel_t *self, dma_periph_type_t src_type, void *src_id,
    dma_periph_type_t dst_type, void *dst_id, dma_size_t size, len_t len);
// TODO: needs testing
code_t dma_ch_deactivate(dma_channel_t *self);
code_t dma_ch_start(dma_channel_t *self);
bool dma_ch_busy(dma_channel_t *self);
code_t dma_ch_await(dma_channel_t *self, ticks_t timeout);
code_t dma_ch_release_claim(dma_channel_t *self);
float dma_ch_get_transfer_progress(dma_channel_t *self);
code_t dma_ch_change_src(dma_channel_t *self, dma_periph_type_t type, void *id);
code_t dma_ch_change_dst(dma_channel_t *self, dma_periph_type_t type, void *id);
code_t dma_ch_change_periph(dma_channel_t *self, dma_target_t target_periph, dma_periph_type_t new_type, void *new_id);
#if OS_CAPS(IO_IRQ)
code_t dma_ch_irq_set_enabled(dma_channel_t *self, bool enabled);
#endif

#endif