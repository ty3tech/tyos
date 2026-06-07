#include "t3/rp2/core.h"
#include "t3/ic/displays/core.h"
#include "t3/ic/displays/display_bus.h"
#include "display_bus_spi4.pio.h"
#include "t3/io/board.h"
#include "t3/sys/kernel.h"
#include "t3/rp2/board.h"
#include "t3/rp2/display.h"


// typedef struct __display_bus_custom_interface {
//     impl_t impl;
//     code_t (*init)(display_bus_t *self, display_bus_config_t *params);
//     code_t (*select)(display_bus_t *self, bool selected);
//     code_t (*set_mode)(display_bus_t *self, io_pin_active_mode_t mode);
//     code_t (*data_mode)(display_bus_t *self);
//     code_t (*write_bytes)(display_bus_t *self, void *data, len_t len);
//     code_t (*write_cmd)(display_bus_t *self, void *cmd, len_t len);
//     code_t (*write_cmd_byte)(display_bus_t *self, byte_t cmd);
//     code_t (*write_data)(display_bus_t *self, void *data, len_t len);
//     code_t (*write_data_byte)(display_bus_t *self, byte_t data);
//     code_t (*write_args)(display_bus_t *self, void *args, len_t len);
//     code_t (*write_arg)(display_bus_t *self, byte_t arg);
//     code_t (*reset)(display_bus_t *self);
//     code_t (*run_seq)(display_bus_t *self, display_bus_seq_t seq, byte_t *data_args);
//     code_t (*get_dma_dst)(display_bus_t *self, void **dst);
// } display_bus_custom_interface_t;


#if OS_CAPS(IC_DISPLAYS)
#if HAL_CAPS(PIO)

#include "hardware/pio.h"

static code_t __rp2_pio_display_bus_init_spi4(display_bus_t *db, display_bus_config_t *params) {
    validate(params != NULL);
    // validatecs(params->impl != NULL, CODE_INVALID_ARGS, "rp2_pio_display_bus_init_spi4: params->impl must point to spi_slave");

    rp2_pio_display_bus_interface_spi4_t *self = (rp2_pio_display_bus_interface_spi4_t *)params->custom_interface->impl;
    // spi_slave_t *spi_slave = (spi_slave_t *)params->impl;
    // validate(spi_slave != NULL);

    // spi_bus_dispose(spi_slave->bus);

    if (self->pio_inst == NULL) {
        pio_inst_t *pio_inst;
        try_fail(board_claim_available_pio_inst(sys.board, &pio_inst));

        self->pio_inst = pio_inst;
    }
    self->pio_inst->impl = self;
    self->offset = pio_add_program(self->pio_inst->pio, &rp2_pio_spi4_display_bus_interface_program);
    
    // io_pin_t *cs = params->pins[DBUS_PINS_SPI4_CS];
    // io_pin_t *dc = params->pins[DBUS_PINS_SPI4_DC];

    io_pin_config_out(self->sck, IO_PIN_FUNC_PIO, IO_DRIVE_DEFAULT, true, false);
    io_pin_config_out(self->mosi, IO_PIN_FUNC_PIO, IO_DRIVE_DEFAULT, true, false);

    uint sck_pin = self->sck->pin_num;
    uint mosi_pin = self->mosi->pin_num;

    // board_release_pin(sys.board, sck_pin);
    // io_pin_reset(spi_slave->bus->sck);
    // spi_slave->bus->sck = NULL;
    // board_release_pin(sys.board, mosi_pin);
    // io_pin_reset(spi_slave->bus->mosi);
    // spi_slave->bus->mosi = NULL;

    rp2_pio_spi4_display_bus_interface_program_init(self->pio_inst->pio, self->pio_inst->sm_inst_num, 
        self->offset, mosi_pin, sck_pin, self->clk_div);
    
    return CODE_SUCCESS;
}

static code_t __rp2_pio_display_write_bytes(display_bus_t *db, void *data, len_t len) {
    rp2_pio_display_bus_interface_spi4_t *self = db->custom_interface->impl;
    validate(self != NULL);
    pio_inst_t *pio_inst = self->pio_inst;
    validate(pio_inst != NULL);

    PIO pio = pio_inst->pio;
    uint8_t sm = pio_inst->sm_inst_num;
    uint8_t *bytes = (uint8_t*)data;

    rp2_pio_spi4_display_bus_interface_wait_idle(pio, sm);

    for (len_t i = 0; i < len; i++) {
        rp2_pio_spi4_display_bus_interface_put(pio, sm, bytes[i]);
    }

    return CODE_SUCCESS;
}

code_t __rp2_pio_display_get_dma_dst(display_bus_t *db, dma_periph_type_t *dst_type, void **dst) {
    rp2_pio_display_bus_interface_spi4_t *self = db->custom_interface->impl;
    validate(self != NULL);
    pio_inst_t *pio_inst = self->pio_inst;
    validate(pio_inst != NULL);
    *dst_type = DMA_PERIPH_PIO;
    *dst = pio_inst;
    // *(volatile void **)dst = &pio_inst->pio->txf[pio_inst->sm_inst_num];
    return CODE_SUCCESS;
}

code_t __rp2_pio_display_set_dc(display_bus_t *db, io_pin_active_mode_t mode) {
    rp2_pio_display_bus_interface_spi4_t *self = db->custom_interface->impl;
    validate(self != NULL);

    // ensure any pending data is sent before changing mode
    rp2_pio_spi4_display_bus_interface_wait_idle(self->pio_inst->pio, self->pio_inst->sm_inst_num);
    return CODE_UNHANDLED;
}

code_t __rp2_pio_display_select(display_bus_t *db, bool selected) {
    rp2_pio_display_bus_interface_spi4_t *self = db->custom_interface->impl;
    validate(self != NULL);

    // ensure any pending data is sent before changing mode
    rp2_pio_spi4_display_bus_interface_wait_idle(self->pio_inst->pio, self->pio_inst->sm_inst_num);
    return CODE_UNHANDLED;
}

code_t rp2_pio_display_bus_interface_spi4(rp2_pio_display_bus_interface_spi4_t *self, 
    io_pin_t *sck, io_pin_t *mosi, float clk_div) {
    pio_inst_t *pio_inst;
    try_fail(board_claim_available_pio_inst(sys.board, &pio_inst));

    self->pio_inst = pio_inst;
    self->offset = 0;
    self->sck = sck;
    self->mosi = mosi;
    self->clk_div = clk_div;
    self->display_interface.impl = self;
    self->display_interface.init = __rp2_pio_display_bus_init_spi4;
    self->display_interface.write_bytes = __rp2_pio_display_write_bytes;
    self->display_interface.get_dma_dst = __rp2_pio_display_get_dma_dst;
    self->display_interface.set_mode = __rp2_pio_display_set_dc;
    self->display_interface.select = __rp2_pio_display_select;
    
    return CODE_SUCCESS;
}

#endif
#endif
