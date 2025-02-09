#pragma once


#include "t3/rp2/core.h"
#include "t3/io/irq.h"


#if OS_CAPS(IO_IRQ)

irq_type_t rp2_irq_num_to_type(inst_num_t inst_num);
inst_num_t rp2_irq_type_to_num(irq_type_t irq_type, inst_num_t sub_inst_num);

code_t rp2_uart_irq_enable(irq_t *irq, bool enable);

#endif