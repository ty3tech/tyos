#include "t3/io/irq.h"
#include "t3/rp2/uart.h"
#include "t3/rp2/spi.h"

// TODO: necessary?
void hal_irq_init(irq_t *self) {
    self->priority = PICO_DEFAULT_IRQ_PRIORITY;
    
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
        return uart_irq_rx_enable(self, true);
    } else if (self->type == IRQ_TYPE_UART_TX) {
        return uart_irq_tx_enable(self, true);
    } else if (self->type == IRQ_TYPE_SPI_RX) {
        return spi_irq_rx_enable(self);
    } else if (self->type == IRQ_TYPE_I2C_RX) {

    } else if (self->type == IRQ_TYPE_GPIO) {
        // GPIO IRQ enable
    } else if (self->type == IRQ_TYPE_DMA) {
        // DMA IRQ enable
    }

    return CODE_UNIMPLEMENTED;
}

code_t hal_irq_disable(irq_t *self) {
    if (self->type == IRQ_TYPE_UART_RX) {
        return uart_irq_rx_enable(self, false);
    } else if (self->type == IRQ_TYPE_UART_TX) {
        return uart_irq_tx_enable(self, false);
    } else if (self->type == IRQ_TYPE_SPI_RX) {
        // return spi_irq_rx_disable(self);
    } else if (self->type == IRQ_TYPE_I2C_RX) {

    } else if (self->type == IRQ_TYPE_GPIO) {
        // GPIO IRQ disable
    } else if (self->type == IRQ_TYPE_DMA) {
        // DMA IRQ disable
    }

    return CODE_UNIMPLEMENTED;
}

//**** IRQ EVENTS ****//
void hal_io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler) {
    gpio_set_irq_enabled_with_callback(pin_num, event_mask, enabled, (gpio_irq_callback_t)handler);
}

void hal_io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled) {
    gpio_set_irq_enabled(pin_num, event_mask, enabled);
}