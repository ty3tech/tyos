#pragma once


#include "t3/io/board.h"
#include "t3/hal/dma.h"


#if HAL_CAPS(DMA)


typedef uint8_t dma_ch_event_id_t;


code_t dma_ch_init(dma_channel_t *self);
// activates the dma channel for use without changing periphs. this assumes
// that the periphs have already been setup via dma_ch_activate_periphs or manually,
// and simply sets up the dma channel for a new transfer.
// this call does not start the transfer, dma_ch_start must be called separately
code_t dma_ch_activate(dma_channel_t *self, dma_size_t size, len_t len);
// sets up both the src and dst periphs, and activates the dma channel for a for a new transfer.
// this call does not start the transfer, dma_ch_start must be called separately
code_t dma_ch_activate_periphs(dma_channel_t *self, dma_periph_type_t src_type, void *src_id,
    dma_periph_type_t dst_type, void *dst_id, dma_size_t size, len_t len);
// Ownership and activation are separate:
//   claim (board_claim_dma_ch / board_claim_available_dma_ch) .. dma_ch_release
//     activate (dma_ch_activate*) .. dma_ch_deactivate
//       start (dma_ch_start) .. finished, or dma_ch_abort
//
// stops a transfer in progress. the peripherals are cleaned up as if it had finished, the
// channel goes back to idle and stays activated, and on_finished is NOT emitted: the
// caller knows it aborted. CODE_NO_CHANGE when nothing was running.
code_t dma_ch_abort(dma_channel_t *self);
// aborts any transfer, turns the channel's interrupt off and clears its peripherals and
// status (including an error status), leaving it inactive and STILL CLAIMED, ready to be
// set up again by the same owner.
code_t dma_ch_deactivate(dma_channel_t *self);
// deactivates the channel and gives it back, so that something else can claim it. the
// caller must not use the channel afterwards.
code_t dma_ch_release(dma_channel_t *self);
// starts the dma transfer on the channel, which requires that the channel is already
// initialized, activated, and configured with periphs using one of the dma_ch_activate functions
code_t dma_ch_start(dma_channel_t *self);
bool dma_ch_can_activate(dma_channel_t *self);
bool dma_ch_is_active(dma_channel_t *self);
bool dma_ch_is_busy(dma_channel_t *self);
bool dma_ch_has_src(dma_channel_t *self);
bool dma_ch_has_dest(dma_channel_t *self);
code_t dma_ch_await(dma_channel_t *self, ticks_t timeout);
float dma_ch_get_transfer_progress(dma_channel_t *self);
code_t dma_ch_change_src(dma_channel_t *self, dma_periph_type_t type, void *id);
code_t dma_ch_change_dst(dma_channel_t *self, dma_periph_type_t type, void *id);
code_t dma_ch_change_periph(dma_channel_t *self, dma_target_t target_periph, dma_periph_type_t new_type, void *new_id);
#if OS_CAPS(IO_IRQ)
code_t dma_ch_irq_set_enabled(dma_channel_t *self, bool enabled);
code_t dma_ch_irq_disable(dma_channel_t *self);
code_t dma_ch_irq_enable(dma_channel_t *self);
#endif

#endif