#pragma once

#include "t3/rp2/core.h"
#include "t3/io/dma.h"


code_t rp2_dma_ch_irq_set_enabled(irq_t *self, bool enabled, inst_num_t *out_dma_inst);
