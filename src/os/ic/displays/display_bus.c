#include "t3/ic/displays/display_bus.h"
#include "t3/io/spi.h"
#include "t3/io/i2c.h"



static const byte_t __default_select_seq[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_PIN_SET(DBUS_PINS_SPI_CS, DBUS_PINS_SPI_CS_ACTIVE), // cs low

    DBUS_END_SEQ()
};

static const byte_t __default_deselect_seq[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_PIN_SET(DBUS_PINS_SPI_CS, DBUS_PINS_SPI_CS_INACTIVE), // cs high

    DBUS_END_SEQ()
};

static const byte_t __default_cmd_mode_seq[] = {
    DBUS_BEGIN_SEQ(),
    
    DBUS_PIN_SET(DBUS_PINS_SPI4_DC, DBUS_PINS_SPI4_DC_CMD_MODE), // dc low

    DBUS_END_SEQ()
};

static const byte_t __default_data_mode_seq[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_PIN_SET(DBUS_PINS_SPI4_DC, DBUS_PINS_SPI4_DC_DATA_MODE), // dc high

    DBUS_END_SEQ()
};

static const byte_t __default_rst_seq[] = {
    DBUS_BEGIN_SEQ(),

    DBUS_PIN_SET(DBUS_PINS_RST, DBUS_PINS_RST_INACTIVE), // rst high
    DBUS_DLY(200),
    DBUS_PIN_SET(DBUS_PINS_RST, DBUS_PINS_RST_ACTIVE), // rst low
    DBUS_DLY(200),
    DBUS_PIN_SET(DBUS_PINS_RST, DBUS_PINS_RST_INACTIVE), // rst high
    DBUS_DLY(200),

    DBUS_END_SEQ()
};

static io_pin_t *__get_pin(display_bus_t *self, dbus_pin_type_t type) {
    if (self->pins != NULL) {
        if (type == DBUS_PIN_TYPE_RST) {
            if (self->pins[DBUS_PINS_RST] != NULL) {
                return self->pins[DBUS_PINS_RST];
            }
        } else if (type == DBUS_PIN_TYPE_CS) {
            if (self->pins[DBUS_PINS_SPI_CS] != NULL) {
                return self->pins[DBUS_PINS_SPI_CS];
            }
        } else if (type == DBUS_PIN_TYPE_DC) {
            if (self->pins[DBUS_PINS_SPI4_DC] != NULL) {
                return self->pins[DBUS_PINS_SPI4_DC];
            }
        }
    }
    return NULL;
}

static display_bus_seq_t __get_seq(display_bus_t *self, dbus_seq_type_t seq_type) {
    switch (seq_type) {
        case DBUS_SEQ_INIT:
            return self->driver->init_seq;
        case DBUS_SEQ_SET_ADDR_WIN:
            return self->driver->set_addr_win_seq;
        case DBUS_SEQ_RESET:
            if (self->driver->reset_seq != NULL) {
                return self->driver->reset_seq;
            } else if (__get_pin(self, DBUS_PIN_TYPE_RST) != NULL) {
                // ensure the driver has a rst pin defined before using the default sequence
                return __default_rst_seq;
            } else {
                return NULL;
            }
        case DBUS_SEQ_SELECT:
            if (self->driver->select_seq != NULL) {
                return self->driver->select_seq;
            } else if (self->interface == DISPLAY_BUS_INTERFACE_SPI4 || 
                self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
                return __default_select_seq;
            } else {
                return NULL;
            }
        case DBUS_SEQ_DESELECT:
            if (self->driver->deselect_seq != NULL) {
                return self->driver->deselect_seq;
            } else if (self->interface == DISPLAY_BUS_INTERFACE_SPI4 || 
                self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
                return __default_deselect_seq;
            } else {
                return NULL;
            }
        case DBUS_SEQ_CMD_MODE:
            if (self->driver->cmd_mode_seq != NULL) {
                return self->driver->cmd_mode_seq;
            } else if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
                return __default_cmd_mode_seq;
            } else {
                return NULL;
            }
        case DBUS_SEQ_DATA_MODE:
            if (self->driver->data_mode_seq != NULL) {
                return self->driver->data_mode_seq;
            } else if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
                return __default_data_mode_seq;
            } else {
                return NULL;
            }
        default:
            return NULL;
    }
}

static void __display_bus_init_spi3(display_bus_t *self, display_bus_init_params_t *params) {
    spi_t *spi = (spi_t *)self->impl;

    self->pins[DBUS_PINS_RST] = params->pins[DBUS_PINS_RST];
    self->pins[DBUS_PINS_SPI_CS] = params->pins[DBUS_PINS_SPI_CS];

    io_pin_set_function(self->pins[DBUS_PINS_SPI4_RST]->pin_num, IO_PIN_FUNC_GPIO);
    io_pin_set_pull(self->pins[DBUS_PINS_SPI4_RST], (params ? params->rst_mode_high : DBUS_PINS_RST_ACTIVE) ? IO_PULL_DOWN : IO_PULL_UP);
    self->pins[DBUS_PINS_SPI4_RST]->value.set(self->pins[DBUS_PINS_SPI4_RST], params ? params->rst_mode_high : DBUS_PINS_RST_ACTIVE);
    
    spi->config.baudrate = self->driver->max_speed_hz;
    spi->config.phase = SPI_PHASE_0;
    spi->config.polarity = SPI_POLARITY_0;
    spi_configure(spi);
}

static void __display_bus_init_spi4(display_bus_t *self, display_bus_init_params_t *params) {
    spi_t *spi = (spi_t *)self->impl;

    self->pins[DBUS_PINS_SPI4_DC] = params->pins[DBUS_PINS_SPI4_DC];

    io_pin_set_function(self->pins[DBUS_PINS_SPI4_DC]->pin_num, IO_PIN_FUNC_GPIO);
    self->pins[DBUS_PINS_SPI4_DC]->value.set(self->pins[DBUS_PINS_SPI4_DC], 
        params ? params->cmd_mode_high : DBUS_PINS_SPI4_DC_CMD_MODE);

    __display_bus_init_spi3(self, params);
}

static void __display_bus_init_i2c(display_bus_t *self, display_bus_init_params_t *params) {
    i2c_dev_t  *i2c_dev = (i2c_dev_t *)self->impl;

    if (params->pins != NULL) {
        self->pins[DBUS_PINS_RST] = params->pins[DBUS_PINS_RST];
    }

    // anything else to do here?
    i2c_dev->i2c->config.baudrate = self->driver->max_speed_hz;
    i2c_reconfigure(i2c_dev->i2c);
}

code_t display_bus_init(display_bus_t *self, display_driver_t *driver, display_bus_init_params_t *params) {
    validate(params != NULL);
    validate(params->impl != NULL);
    self->driver = driver;
    self->interface = params->interface;
    self->impl = params->impl;
    
    for (uint8_t i = 0; i < DBUS_PINS_MAX_COUNT; i++) {
        self->pins[i] = NULL;
    }

    if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
        __display_bus_init_spi4(self, params);
    } else if (self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
        __display_bus_init_spi3(self, params);
    } else if (self->interface == DISPLAY_BUS_INTERFACE_I2C) {
        __display_bus_init_i2c(self, params);
    } else {
        error(CODE_UNIMPLEMENTED, "Unsupported display_bus_interface type: %u", self->interface);
    }
}

// TODO: change to support "display_bus_pin_t" to make pin configuration more flexible
// this will break down as soon as a display doesn't have the same 2 pins or
// the active state is different
// void display_bus_init2(display_bus_t *self, display_bus_interface_t interface, 
//     void *impl, uint32_t max_speed_hz, io_pin_t *dc, io_pin_t *rst) {
//     self->interface = interface;
//     self->impl = impl;
//     self->dc = dc;
//     self->rst = rst;
//     self->rst_mode = false;
//     self->cs_mode = false;
//     self->cmd_mode = false;
//     self->rst_interval_ms = 200;
    
//     if (dc != NULL) {
//         io_pin_set_function(self->dc->pin_num, IO_PIN_FUNC_GPIO);
//         dc->value.set(self->dc, self->cmd_mode);
//     }

//     if (rst != NULL) {
//         io_pin_set_function(self->rst->pin_num, IO_PIN_FUNC_GPIO);
//         io_pin_set_pull(self->rst, self->rst_mode ? IO_PULL_DOWN : IO_PULL_UP);
//         self->rst->value.set(self->rst, self->rst_mode);
//     }

//     if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
//         __display_bus_init_spi4(self, max_speed_hz);
//     } else if (self->interface == DISPLAY_BUS_INTERFACE_I2C) {
//         __display_bus_init_i2c(self, max_speed_hz);
//     } else {
//         error(CODE_UNIMPLEMENTED, "Unsupported display_bus_interface type: %u", self->interface);
//     }
// }

static void __display_bus_select(display_bus_t *self, bool selected) {
    display_bus_seq_t seq = __get_seq(self, selected ? DBUS_SEQ_SELECT : DBUS_SEQ_DESELECT);
    if (seq != NULL) {
        display_bus_run_seq(self, seq, NULL);
    }

    // TODO: should this be an option, or force the user to provide a sequence?
    // if (self->interface == DISPLAY_BUS_INTERFACE_SPI4 ||
    //     self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
    //     spi_t *spi = (spi_t *)self->driver->bus_impl;
    //     spi->cs->value.set(spi->cs, selected ? self->cs_mode : !self->cs_mode);
    // }
}

static void __display_bus_cmd_mode(display_bus_t *self) {
    display_bus_seq_t seq = __get_seq(self, DBUS_SEQ_CMD_MODE);
    if (seq != NULL) {
        display_bus_run_seq(self, seq, NULL);
    }

    // TODO: should this be an option, or force the user to provide a sequence?
    // if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
    //     self->dc->value.set(self->dc, self->cmd_mode);
    // }
}

static void __display_bus_data_mode(display_bus_t *self) {
    display_bus_seq_t seq = __get_seq(self, DBUS_SEQ_DATA_MODE);
    if (seq != NULL) {
        display_bus_run_seq(self, seq, NULL);
    }

    // TODO: should this be an option, or force the user to provide a sequence?
    // if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
    //     self->driver->pins[DBUS_PINS_SPI4_DC]
    //     self->dc->value.set(self->dc, !self->cmd_mode);
    // }
}

static code_t __display_bus_write_bytes(display_bus_t *self, void *data, len_t len) {
    if (self->interface == DISPLAY_BUS_INTERFACE_SPI4 ||
        self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
        spi_t *spi = (spi_t *)self->impl;
        spi->stream.write(&spi->stream, data, len);
    } else if (self->interface == DISPLAY_BUS_INTERFACE_I2C) {
        i2c_dev_t *i2c_dev = (i2c_dev_t *)self->impl;
        i2c_dev->stream.write(&i2c_dev->stream, data, len);
    } else {
        return error(CODE_UNIMPLEMENTED, "Unsupported display_bus_interface type: %u", self->interface);
    }

    return CODE_SUCCESS;
}

static code_t __display_bus_write_cmd(display_bus_t *self, void *cmd, len_t len) {
    __display_bus_cmd_mode(self);
    code_t result = CODE_NO_DATA;

    if (cmd != NULL && len > 0) {
        __display_bus_select(self, true);
        result = __display_bus_write_bytes(self, cmd, len);
        __display_bus_select(self, false);
    }

    return result;
}

static code_t __display_bus_write_cmd_arg(display_bus_t *self, byte_t arg) {
    // assumes we're in command mode and selected already
    return __display_bus_write_bytes(self, &arg, 1);
}

static code_t __display_bus_write_cmd_byte(display_bus_t *self, byte_t cmd) {
    return __display_bus_write_cmd(self, &cmd, 1);
}

code_t display_bus_write_data(display_bus_t *self, void *data, len_t len) {
    __display_bus_data_mode(self);
    code_t result = CODE_NO_DATA;

    if (data != NULL && len > 0) {
        __display_bus_select(self, true);
        result = __display_bus_write_bytes(self, data, len);
        __display_bus_select(self, false);
    }

    return result;
}

static code_t __display_bus_write_data_byte(display_bus_t *self, byte_t data) {
    return display_bus_write_data(self, &data, 1);
}

code_t display_bus_reset(display_bus_t *self) {
    display_bus_seq_t seq = __get_seq(self, DBUS_SEQ_RESET);
    if (seq != NULL) {
        display_bus_run_seq(self, seq, NULL);
    }

    // if (self->rst == NULL) {
    //     return CODE_UNIMPLEMENTED;
    // }

    // // TODO: make this more configurable? maybe a reset sequence? 
    // self->rst->value.set(self->rst, !self->rst_mode);
    // sleep_ms(self->rst_interval_ms);
    // self->rst->value.set(self->rst, self->rst_mode);
    // sleep_ms(self->rst_interval_ms);
    // self->rst->value.set(self->rst, !self->rst_mode);
    // sleep_ms(self->rst_interval_ms);

    return CODE_SUCCESS;
}


code_t display_bus_run_seq(display_bus_t *self, display_bus_seq_t seq, byte_t *data_args) {
    if (seq == NULL) {
        return error(CODE_NULL_REF, "display_bus_seq_t is NULL");
    }
    
    len_t i = 0;
    len_t ida = 0;

    if (seq[i] != DBUS_OP_BEGIN_SEQ) {
        return error(CODE_UNIMPLEMENTED, "expected DBUS_OP_BEGIN_SEQ operation: %u", seq[i]);
    }

    byte_t cmd = seq[++i];

    while (cmd != DBUS_OP_END_SEQ) {
        switch (cmd) {
            case DBUS_OP_CMD:
                __display_bus_write_cmd_byte(self, seq[++i]);
                break;
            case DBUS_OP_ARG:
                __display_bus_write_cmd_arg(self, seq[++i]);
                break;
            case DBUS_OP_DATA:
                __display_bus_write_data_byte(self, seq[++i]);
                break;
            case DBUS_OP_DLY:
                sleep_ms(seq[++i]);
                break;
            case DBUS_OP_DATA_ARG:
                __display_bus_write_cmd_arg(self, data_args[ida++]);
                break;
            case DBUS_OP_PIN_HIGH:
                self->pins[seq[++i]]->value.set(self->pins[seq[i]], true);
                break;
            case DBUS_OP_PIN_LOW:
                self->pins[seq[++i]]->value.set(self->pins[seq[i]], false);
                break;
            case DBUS_OP_ACTIVE:
                io_pin_set_active(self->pins[seq[++i]], true);
                break;
            case DBUS_OP_INACTIVE:
                io_pin_set_active(self->pins[seq[++i]], false);
                break;
            default:
                return error(CODE_UNIMPLEMENTED, "Unsupported display_bus_seq_t operation: %u", cmd);
        }
        
        cmd = seq[++i];
    }

    return CODE_SUCCESS;
}
