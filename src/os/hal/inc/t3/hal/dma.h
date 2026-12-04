#pragma once


#include "t3/hal/core.h"
#include "t3/hal/irq.h"
#include "t3/core/stream.h"
#include "t3/hal/claims.h"


#if HAL_CAPS(DMA)

struct __dma_ctrl;

typedef enum {
    DMA_DIR_TX,
    DMA_DIR_RX,
} dma_dir_t;

typedef enum {
    DMA_TARGET_SRC,
    DMA_TARGET_DEST,
} dma_target_t;

typedef enum {
    DMA_PERIPH_NONE,
    DMA_PERIPH_RAM,
    DMA_PERIPH_ADC,
    DMA_PERIPH_DAC,
    DMA_PERIPH_SPI_DEVICE,
    DMA_PERIPH_SPI_SLAVE,
    DMA_PERIPH_SPI_SLAVE_INST_NUM,
    DMA_PERIPH_SPI_MASTER,
    DMA_PERIPH_UART,
    DMA_PERIPH_I2C,
    DMA_PERIPH_STREAM,
#if HAL_CAPS(PIO)
    DMA_PERIPH_PIO,
#endif
    DMA_PERIPH_UNKNOWN,
} dma_periph_type_t;

// TODO: the status terminology can be a bit confusing here... active may indicate that
// a tranfer is ongoing, but in our case active means 'activated' by user code and ready to start transfers
// 'initialized' means the channel has been setup but not yet activated by the user, and therefor
// not yet ready to start transfers, and 'busy' means a transfer is ongoing...
// not sure if a better naming scheme is possible without being too verbose
typedef enum {
    // dma channel is not yet initialized by the system and is not ready to be activated by user code
    DMA_CH_STATUS_UNINITIALIZED,
    // dma channel is initialized and ready to be activated by user code, but not yet ready to start transfers
    DMA_CH_STATUS_INACTIVE,
    // dma channel is initialized, activated, and ready to start transfers but currently idle and not transferring
    DMA_CH_STATUS_IDLE,
    // dma channel is currently performing a transfer
    DMA_CH_STATUS_BUSY,
    // dma channel encountered an error that needs to be resolved
    DMA_CH_STATUS_ERROR,
} dma_ch_status_t;

typedef enum {
    DMA_WORD_SIZE_8 = 8,
    DMA_WORD_SIZE_16 = 16,
    DMA_WORD_SIZE_32 = 32,
} dma_size_t;

typedef struct {
    dma_periph_type_t type;
    dma_dir_t dir;
    void *impl;
    volatile void *write_addr;
    const volatile void *read_addr;
    stream_t *stream; // TODO: no longer necessary?
    bool auto_increment;
} dma_periph_t;

typedef struct {
    inst_num_t channel;
    dma_periph_t src;
    // const volatile void *src_addr;
    dma_periph_t dst;
    // volatile void *dst_addr;
    dma_size_t size;
    len_t len;
    dma_ch_status_t status;
#if OS_CAPS(CORE_EVENTS)
    //TODO: use event_manager or individual events?
    event_t on_finished;
    event_t on_aborted;
#endif
#if OS_CAPS(IO_IRQ)
    irq_t *irq;
#endif
    void *impl;
    struct __dma_ctrl *ctrl;
} dma_channel_t; // TODO: rename to dma_ch_t?

// TODO: should we break out controller from channel?
typedef struct __dma_ctrl {
    inst_num_t channel_count;
    dma_channel_t channels[BOARD_DMA_CH_COUNT];
    struct __board *board;
    hw_claims_t claims;
} dma_ctrl_t;

typedef struct {
    dma_size_t size;
    len_t len;
} dma_transfer_t;


extern code_t hal_dma_ch_init(dma_channel_t *self, code_t(*on_irq_transfer_finished)(dma_channel_t *self), 
    event_t *on_manual_transfer_finished);
// any HAL-specific activation steps for the DMA channel would go here, HW locks or claims released,
// status bits reset, etc.
extern code_t hal_dma_ch_activate(dma_channel_t *dma);
// Claims. The framework's own claim (board_claim_dma_ch) is the one that counts. These two
// let a port keep its SDK's bookkeeping in step with it, and are both optional.
//
// false when the port knows the channel is taken by something outside the framework (an
// SDK library that claimed it for itself). such a channel is never handed out.
extern bool hal_dma_ch_is_available(dma_channel_t *dma);
// records the claim in the port's SDK. called by board_claim_dma_ch after the framework's
// claim succeeded. the counterpart is hal_dma_ch_release.
extern code_t hal_dma_ch_claim(dma_channel_t *dma);
// puts the channel's hardware back to an unconfigured state. the channel stays claimed: the
// opposite of hal_dma_ch_activate, not of claiming. see hal_dma_ch_release.
extern code_t hal_dma_ch_deactivate(dma_channel_t *dma);
// gives up whatever claim the port's own SDK holds on the channel. called by dma_ch_release
// after the channel has been deactivated. optional: the default does nothing.
extern code_t hal_dma_ch_release(dma_channel_t *dma);
extern code_t hal_dma_deinit(dma_channel_t *dma);
extern code_t hal_dma_ch_start(dma_channel_t *dma);
// aborts a transfer in progress and does the same peripheral clean-up that a transfer does
// when it finishes (releasing an SPI slave's CS, say). no finished event is raised.
extern code_t hal_dma_ch_abort(dma_channel_t *dma);
extern code_t hal_dma_find_unused_channel(struct __board *board, inst_num_t *ch_out);
extern bool hal_dma_ch_can_activate(dma_channel_t *self);
extern bool hal_dma_ch_is_active(dma_channel_t *self);
extern bool hal_dma_ch_is_busy(dma_channel_t *self);
extern code_t hal_dma_ch_await(dma_channel_t *self, ticks_t timeout);
uint32_t hal_dma_ch_get_transfer_remaining(dma_channel_t *self);
code_t hal_dma_ch_change_src(dma_channel_t *dma);
code_t hal_dma_ch_change_dst(dma_channel_t *dma);
#if OS_CAPS(IO_IRQ)
// which of the board's interrupts this channel's completion is reported on. several
// channels may get the same answer: DMA interrupt lines are shared.
extern code_t hal_dma_ch_get_irq_inst_num(dma_channel_t *self, inst_num_t *out_irq_inst);
// turns this one channel's completion request on that line on or off. the line itself (its
// handler, and whether the CPU takes it) is switched by the irq layer: on when the first
// channel is enabled on it, off when the last is disabled. optional: the default does
// nothing, for ports whose DMA has no per-channel enable.
extern code_t hal_dma_ch_irq_set_enabled(dma_channel_t *self, bool enabled);
#endif

#endif
