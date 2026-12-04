#pragma once

#include "t3/rp2/core.h"
#include "t3/io/i2c.h"

// DMA to an I2C device. Used by the port's DMA code (src/dma.c) for a channel whose
// destination is DMA_PERIPH_I2C. How it works is in src/i2c.c and the port's README.

// gets the bus ready for a DMA channel to send len bytes from src to slave as one
// transaction. on success *words is what the channel has to read: len 16-bit words,
// to be written one at a time to *data_cmd, paced by *dreq.
// every successful call has to be followed by rp2_i2c_dma_end.
code_t rp2_i2c_dma_begin(i2c_slave_t *slave, const byte_t *src, len_t len,
    const volatile void **words, volatile void **data_cmd, uint *dreq);
// the channel is done with the bus: it wrote every word (aborted = false) or it was
// stopped before that (aborted = true, the transaction is cut short with a STOP).
// safe to call from the DMA interrupt.
void rp2_i2c_dma_end(i2c_slave_t *slave, bool aborted);
