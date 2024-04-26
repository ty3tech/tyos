#include "t3/io/irq.h"
#include "t3/rp2/uart.h"
#include "t3/rp2/spi.h"

// TODO: necessary?
void hal_irq_init(irq_t *self) {
    if (self->type == IRQ_TYPE_UART_RX) {
        // UART IRQ initialization
    } else if (self->type == IRQ_TYPE_GPIO) {
        // GPIO IRQ initialization
    } else if (self->type == IRQ_TYPE_DMA) {
        // DMA IRQ initialization
    }
}

code_t hal_irq_enable(irq_t *self) {
    if (self->type == IRQ_TYPE_UART_RX) {
        return uart_irq_rx_enable(self);
    } else if (self->type == IRQ_TYPE_SPI_RX) {
        return spi_irq_rx_enable(self);
    } else if (self->type == IRQ_TYPE_I2C_RX) {

    } else if (self->type == IRQ_TYPE_GPIO) {
        // GPIO IRQ enable
    } else if (self->type == IRQ_TYPE_DMA) {
        // DMA IRQ enable
    }

    return CODE_INVALID_TYPE;
}