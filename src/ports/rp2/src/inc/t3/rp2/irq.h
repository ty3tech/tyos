#pragma once


#include "t3/rp2/core.h"
#include "t3/io/irq.h"


#if OS_CAPS(IO_IRQ)

#if __RP2040__
#define RP2_IRQ_MAX 31
#define RP2_USER_IRQ_MIN 26
#define RP2_USER_IRQ_MAX RP2_IRQ_MAX
#elif __RP2350__
#define RP2_IRQ_MAX IRQ_COUNT
#define RP2_USER_IRQ_MIN SPARE_IRQ_0
#define RP2_USER_IRQ_MAX SPARE_IRQ_5
#endif

typedef code_t (*irq_enable_cb)(irq_t *irq, bool enable);


irq_type_t rp2_irq_num_to_type(inst_num_t inst_num);
inst_num_t rp2_irq_type_to_num(irq_type_t irq_type, inst_num_t sub_inst_num);

code_t rp2_uart_irq_enable(irq_t *irq, bool enable);

code_t rp2_irq_register_irq_init(irq_type_t irq_type, irq_enable_cb pre_cb, irq_enable_cb post_cb);

#endif