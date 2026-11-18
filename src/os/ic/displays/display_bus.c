#include "t3/ic/displays/display_bus.h"
#include "t3/io/spi.h"
#include "t3/io/i2c.h"


#if OS_CAPS(IC_DISPLAYS)


static code_t __display_bus_run_seq(display_bus_t *self, bool select, bool deselect, display_bus_seq_t seq, byte_t *data_args);
static code_t __display_bus_write_raw_byte(display_bus_t *self, byte_t raw);


#define DBUS_PIN_CS (self->pins[DBUS_PINS_SPI_CS])
#define DBUS_PIN_DC (self->pins[DBUS_PINS_SPI4_DC])
#define DBUS_PIN_RST (self->pins[DBUS_PINS_RST])
#define DBUS_PIN_DELAY() 
// #define DBUS_PIN_DELAY() hal_wait_ticks(1)

static const char *__get_pin_name(display_bus_t *self, uint8_t pin_idx) {
    if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
        switch (pin_idx) {
            case DBUS_PINS_SPI_CS:
                return "SPI_CS";
            case DBUS_PINS_SPI4_DC:
                return "SPI_DC";
            case DBUS_PINS_SPI4_RST:
                return "SPI_RST";
            default:
                return "UNKNOWN";
        }
    } else if (self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
        switch (pin_idx) {
            case DBUS_PINS_SPI3_CS:
                return "SPI_CS";
            case DBUS_PINS_SPI3_RST:
                return "SPI_RST";
            default:
                return "UNKNOWN";
        }
    } else if (self->interface == DISPLAY_BUS_INTERFACE_I2C || self->interface == DISPLAY_BUS_INTERFACE_I2C_HS) {
        switch (pin_idx) {
            case DBUS_PINS_I2C_RST:
                return "I2C_RST";
            default:
                return "UNKNOWN";
        }
    } else {
        // TODO: handle other interfaces that have standard pin assignments (e.g. parallel)
        return "UNKNOWN";
    }
}

// TODO: pass the pin active states in as args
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
    // TODO: pass the active states in as args
    DBUS_PIN_SET(DBUS_PINS_RST, DBUS_PINS_RST_ACTIVE), // rst low
    DBUS_DLY(200),
    DBUS_PIN_SET(DBUS_PINS_RST, DBUS_PINS_RST_INACTIVE), // rst high
    DBUS_DLY(200),

    DBUS_END_SEQ()
};

static io_pin_t *__get_pin(display_bus_t *self, dbus_pin_type_t type) {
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
    } else {
        error(CODE_UNIMPLEMENTED, "unimplemented dbus_pin_type_t: %i", type);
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
            if (self->driver->mode_change.mode_change_type == DBUS_MODE_CHANGE_TYPE_SEQ && 
                self->driver->mode_change.seq.cmd_mode_seq != NULL) {
                return self->driver->mode_change.seq.cmd_mode_seq;
            }

            if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
                return __default_cmd_mode_seq;
            } else {
                return NULL;
            }
        case DBUS_SEQ_DATA_MODE:
            if (self->driver->mode_change.mode_change_type == DBUS_MODE_CHANGE_TYPE_SEQ && 
                self->driver->mode_change.seq.data_mode_seq != NULL) {
                return self->driver->mode_change.seq.data_mode_seq;
            }

            if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
                return __default_data_mode_seq;
            } else {
                return NULL;
            }
        default:
            return NULL;
    }
}

static const char * __get_seq_type_name(display_bus_t *self, dbus_seq_type_t seq_type) {
    switch (seq_type) {
        case DBUS_SEQ_INIT:
            return "init";
        case DBUS_SEQ_SET_ADDR_WIN:
            return "set_addr_win";
        case DBUS_SEQ_RESET:
            return "reset";
        case DBUS_SEQ_SELECT:
            return "select";
        case DBUS_SEQ_DESELECT:
            return "deselect";
        case DBUS_SEQ_CMD_MODE:
            return "cmd_mode";
        case DBUS_SEQ_DATA_MODE:
            return "data_mode";
        default:
            return NULL;
    }
}

static const char * __get_seq_name(display_bus_t *self, display_bus_seq_t seq) {
    if (seq == NULL) {
        return NULL;
    }

    if (seq == self->driver->init_seq) {
        return "init";
    } else if (seq == self->driver->set_addr_win_seq) {
        return "set_addr_win";
    } else if (seq == self->driver->reset_seq) {
        return "reset";
    } else if (seq == self->driver->select_seq) {
        return "select";
    } else if (seq == self->driver->deselect_seq) {
        return "deselect";
    } else if (self->driver->mode_change.mode_change_type == DBUS_MODE_CHANGE_TYPE_SEQ && 
            (seq == self->driver->mode_change.seq.cmd_mode_seq || 
            seq == self->driver->mode_change.seq.data_mode_seq || 
            seq == self->driver->mode_change.seq.args_mode_seq)) {
        if (seq == self->driver->mode_change.seq.cmd_mode_seq) {
            return "cmd_mode";
        } else if (seq == self->driver->mode_change.seq.data_mode_seq) {
            return "data_mode";
        } else if (seq == self->driver->mode_change.seq.args_mode_seq) {
            return "args_mode";
        }
    }
    return NULL;
}

#if OS_CAPS(IO_SPI)
static code_t __display_bus_init_spi3(display_bus_t *self, display_bus_config_t *params) {
    if (params->pins[DBUS_PINS_RST] == NULL) {
        warn("__display_bus_init_spi3: params->pins[DBUS_PINS_RST] is NULL");
    } else {
        self->pins[DBUS_PINS_RST] = params->pins[DBUS_PINS_RST];
        // io_pin_set_function(self->pins[DBUS_PINS_SPI4_RST], IO_PIN_FUNC_GPIO);
        // self->pins[DBUS_PINS_RST]->active_high = self->driver->rst_mode;
        // io_pin_set_pull(self->pins[DBUS_PINS_SPI4_RST], (params ? self->driver->rst_mode : DBUS_PINS_RST_ACTIVE) ? IO_PULL_UP : IO_PULL_DOWN);
        // io_pin_set_active(self->pins[DBUS_PINS_SPI4_RST], true);
        io_pin_config_out(self->pins[DBUS_PINS_SPI4_RST], IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, self->driver->rst_mode, !self->driver->rst_mode);
        self->pins[DBUS_PINS_SPI4_RST]->pull.set(self->pins[DBUS_PINS_SPI4_RST], params ? self->driver->rst_mode : (DBUS_PINS_RST_ACTIVE ? IO_PULL_UP : IO_PULL_DOWN));
    }

    if (params->pins[DBUS_PINS_SPI_CS] == NULL) {
        self->pins[DBUS_PINS_SPI_CS] = NULL;
        warn("__display_bus_init_spi3: params->pins[DBUS_PINS_SPI_CS] is NULL");
    } else {
        self->pins[DBUS_PINS_SPI_CS] = params->pins[DBUS_PINS_SPI_CS];
        // io_pin_set_function(self->pins[DBUS_PINS_SPI_CS], IO_PIN_FUNC_GPIO);
        // self->pins[DBUS_PINS_SPI_CS]->active_high = self->driver->cs_mode;
        // io_pin_set_pull(self->pins[DBUS_PINS_SPI_CS], (params ? self->driver->cs_mode : DBUS_PINS_SPI_CS_ACTIVE) ? IO_PULL_DOWN : IO_PULL_UP);
        // io_pin_set_active(self->pins[DBUS_PINS_SPI_CS], false);
        io_pin_config_out(self->pins[DBUS_PINS_SPI_CS], IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, self->driver->cs_mode, !self->driver->cs_mode);
        self->pins[DBUS_PINS_SPI_CS]->pull.set(self->pins[DBUS_PINS_SPI_CS], params ? self->driver->cs_mode : (DBUS_PINS_SPI_CS_ACTIVE ? IO_PULL_DOWN : IO_PULL_UP));
    }

    if (self->impl != NULL) {
        spi_slave_t *slave = (spi_slave_t *)self->impl;
        
        spi_bus_t *spi = slave->bus;

        // serial_config_t config;
        // spi_default_config(&config);
        
        slave->config.baudrate = self->driver->max_speed_hz;

        if (params->serial_config != NULL) {
            slave->config = *params->serial_config;
        } 
        // config.phase = SPI_PHASE_0;
        // config.polarity = SPI_POLARITY_0;
        // spi_bus_activate_slave_mode(spi, self->pins[DBUS_PINS_SPI_CS], &config, NULL);
        spi_bus_configure(spi, &slave->config);
    } else if (self->custom_interface == NULL) {
        return error(CODE_INVALID_ARGS, "display_bus_init_spi: spi_slave was not provided and no custom_interface is set.");
    }

    return CODE_SUCCESS;
}

static code_t __display_bus_init_spi4(display_bus_t *self, display_bus_config_t *params) {
    // spi_bus_t *spi = (spi_bus_t *)self->impl;

    if (params->pins[DBUS_PINS_SPI4_DC] == NULL) {
        warn("__display_bus_init_spi4: params->pins[DBUS_PINS_SPI4_DC] is NULL");
    } else {
        self->pins[DBUS_PINS_SPI4_DC] = params->pins[DBUS_PINS_SPI4_DC];
        // io_pin_set_function(self->pins[DBUS_PINS_SPI4_DC], IO_PIN_FUNC_GPIO);
        // self->pins[DBUS_PINS_SPI4_DC]->value.set(self->pins[DBUS_PINS_SPI4_DC], self->driver->cmd_mode);
        if (self->driver->mode_change.mode_change_type == DBUS_MODE_CHANGE_TYPE_PIN) {
            bool cmd_active_high = (self->driver->mode_change.pins_cad & DBUS_MODE_CMD) != 0;
            io_pin_config_out(self->pins[DBUS_PINS_SPI4_DC], IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, cmd_active_high, cmd_active_high);
        } 
        // else {
        //     self->pins[DBUS_PINS_SPI4_DC]->active_high = IO_PIN_ACTIVE_LOW;
        // }
        // io_pin_config_out(self->pins[DBUS_PINS_SPI4_DC], IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, self->driver->cmd_mode, self->driver->cmd_mode);
    }
    
    return __display_bus_init_spi3(self, params);
}
#endif

#if OS_CAPS(IO_I2C)
static code_t __display_bus_init_i2c(display_bus_t *self, display_bus_config_t *params) {
    if (params->pins != NULL) {
        self->pins[DBUS_PINS_RST] = params->pins[DBUS_PINS_RST];
    }

    if (self->impl != NULL) {
        // TODO: what about params->serial_config?
        i2c_dev_t  *i2c_dev = (i2c_dev_t *)self->impl;
        i2c_dev->i2c->config.baudrate = self->driver->max_speed_hz;
        return i2c_reconfigure(i2c_dev->i2c);
    } else if (self->custom_interface == NULL) {
        return error(CODE_INVALID_ARGS, "display_bus_init_i2c: i2c_dev was not provided and no custom_interface is set.");
    }

    return CODE_SUCCESS;
}
#endif


code_t display_bus_init(display_bus_t *self, display_driver_t *driver, display_bus_config_t *params) {
    validate(params != NULL);
    code_t result = CODE_SUCCESS;
    
    self->driver = driver;
    self->interface = params->interface;
    self->impl = params->impl;
    self->custom_interface = params->custom_interface;
    self->log = params->log;

    if (self->log == NULL && params->log_config != NULL) {
        self->log = MALLOC0(sizeof(component_log_t));
        validate_alloc(self->log);
    }

    if (self->log != NULL) {
        if (params->log_config != NULL) {
            component_log_init(self->log, self, "display_bus", params->log_config);
        } else {
            component_log_init(self->log, self, "display_bus", &LOG_CONFIG());
        }
    }

    if (params->serial_config == NULL) {
        params->serial_config = &driver->serial_config;
    }

    for (uint8_t i = 0; i < DBUS_PINS_MAX_COUNT; i++) {
        self->pins[i] = NULL;
    }

    if (self->interface == DISPLAY_BUS_INTERFACE_CUSTOM) {
        // initialized below. using a custom interface does not require that the 
        // interface type be set to CUSTOM. it can leverage an existing interface
        // such as SPI, and then override certain functions on top of it.
        // if interface is set to CUSTOM, no other interface types will be initialized.
#if OS_CAPS(IO_SPI)
    } else if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
        result = __display_bus_init_spi4(self, params);
    } else if (self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
        result = __display_bus_init_spi3(self, params);
#endif
#if OS_CAPS(IO_I2C)
    } else if (self->interface == DISPLAY_BUS_INTERFACE_I2C) {
        result = __display_bus_init_i2c(self, params);
#endif
    } else {
        return error(CODE_UNIMPLEMENTED, "Unsupported display_bus_interface type: %u", self->interface);
    }

    if (self->custom_interface != NULL && self->custom_interface->init != NULL) {
        result = self->custom_interface->init(self, params);
    }

    return result;
}

static code_t __display_bus_select(display_bus_t *self, bool selected) {
    DBUS_PIN_DELAY();
    if (self->custom_interface != NULL && self->custom_interface->select != NULL) {
        if (self->custom_interface->select(self, selected) == CODE_SUCCESS) {
            DBUS_PIN_DELAY();
            return CODE_SUCCESS;
        }
    }

    if (self->driver->use_seq_for_pin_ops) {
        display_bus_seq_t seq = __get_seq(self, selected ? DBUS_SEQ_SELECT : DBUS_SEQ_DESELECT);
        if (seq != NULL) {
            code_t result = __display_bus_run_seq(self, false, false, seq, NULL);
            DBUS_PIN_DELAY();
            return result;
        } else {
            error(CODE_UNIMPLEMENTED, "No sequence defined for SEQ_SELECT");
        }
    }

#if OS_CAPS(IO_SPI)
    if (self->interface == DISPLAY_BUS_INTERFACE_SPI4 ||
        self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
        spi_slave_t *slave = (spi_slave_t *)self->impl;
#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
        component_debug(self->log, "  DBUS: SPI%u %s)", slave->device != NULL ? slave->bus->inst_num : 0xFF, selected ? "SELECT" : "DESELECT");
#endif
        try_fail(spi_slave_select(slave, selected, false));

        // if (selected) {
        //     try_fail(spi_bus_set_target(slave->bus, slave->device));
        // } else {
        //     if (slave->bus->target == slave->device) {
        //         try_fail(spi_bus_clear_target(slave->bus));
        //     }
        // }

        DBUS_PIN_DELAY();
        return CODE_SUCCESS;

        // if (DBUS_PIN_CS != NULL) {
        //     DBUS_PIN_CS->value.set(DBUS_PIN_CS, selected ? self->driver->cs_mode : !self->driver->cs_mode);
        //     DBUS_PIN_DELAY();
        //     return CODE_SUCCESS;
        // } else if (self->impl != NULL) {
        //     spi_slave_t *slave = (spi_slave_t *)self->impl;
        //     if (slave->cs == NULL) {
        //         return error(CODE_NULL_REF, "spi_slave_t->cs is NULL");
        //     }
        //     slave->cs->value.set(slave->cs, selected ? self->driver->cs_mode : !self->driver->cs_mode);
        //     DBUS_PIN_DELAY();
        //     return CODE_SUCCESS;
        // }
    }
#endif

    return CODE_UNIMPLEMENTED;
}

const char *__display_bus_mode_name(dbus_mode_t mode) {
    switch (mode) {
        case DBUS_MODE_CMD:
            return "CMD";
        case DBUS_MODE_DATA:
            return "DATA";
        case DBUS_MODE_ARGS:
            return "ARGS";
        default:
            return NULL;
    }
}

code_t display_bus_set_mode(display_bus_t *self, dbus_mode_t mode) {
    DBUS_PIN_DELAY();        
    if (self->custom_interface != NULL && self->custom_interface->set_mode != NULL) {
        if (self->custom_interface->set_mode(self, mode) == CODE_SUCCESS) {
            DBUS_PIN_DELAY();
            return CODE_SUCCESS;
        }
    }

    if (self->driver->mode_change.mode_change_type == DBUS_MODE_CHANGE_TYPE_PIN) {
        io_pin_t *dc_pin = DBUS_PIN_DC;

        if (DBUS_PIN_DC != NULL) {
#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
            component_debug(self->log, "  DBUS: MODE[DC=%u, MODE=%s]", (self->driver->mode_change.pins_cad & mode) != 0, __display_bus_mode_name(mode));
#endif
            DBUS_PIN_DC->value.set(DBUS_PIN_DC, self->driver->mode_change.pins_cad & mode);
            DBUS_PIN_DELAY();
            return CODE_SUCCESS;
        } else {
            return error(CODE_NULL_REF, "DBUS_PIN_DC is NULL but driver mode_change_type is PIN");
        }

        // if (mode == DBUS_MODE_CMD || mode == DBUS_MODE_DATA) {
        //     dc_pin = __get_pin(self, DBUS_PIN_TYPE_DC);
        //     if (DBUS_PIN_DC != NULL) {
        //         DBUS_PIN_DC->value.set(DBUS_PIN_DC, mode);
        //         DBUS_PIN_DELAY();
        //         return CODE_SUCCESS;
        //     }
        // }
        // return display_bus_set_mode(self, (self->driver->dbus_cad & mode) > 0);
        // return display_bus_set_mode(self, (self->driver->dbus_cad & 0b001) > 0);
    } else if (self->driver->mode_change.mode_change_type == DBUS_MODE_CHANGE_TYPE_BYTE) {
        // if (mode == DBUS_MODE_CMD) {
        //     return __display_bus_write_raw_byte(self, self->driver->mode_change.bytes.cmd_mode_byte);
        // } else if (mode == DBUS_MODE_DATA) {
        //     return __display_bus_write_raw_byte(self, self->driver->mode_change.bytes.data_mode_byte);
        // } else if (mode == DBUS_MODE_ARGS) {
        //     if (self->driver->mode_change.bytes.args_mode_byte.has_value) {
        //         return __display_bus_write_raw_byte(self, self->driver->mode_change.bytes.args_mode_byte.value);
        //     }
        // } else {
        //     return error(CODE_INVALID_ARGS, "Invalid dbus_mode_t: %u", mode);
        // }
    } else if (self->driver->mode_change.mode_change_type == DBUS_MODE_CHANGE_TYPE_SEQ) {
        display_bus_seq_t seq = NULL;

        if (mode == DBUS_MODE_CMD) {
            seq = __get_seq(self, DBUS_SEQ_CMD_MODE);
        } else if (mode == DBUS_MODE_DATA) {
            seq = __get_seq(self, DBUS_SEQ_DATA_MODE);
        } else if (mode == DBUS_MODE_ARGS) {
            seq = __get_seq(self, DBUS_SEQ_ARGS_MODE);
        } else {
            return error(CODE_INVALID_ARGS, "Invalid dbus_mode_t: %u", mode);
        }

        if (seq != NULL) {
            code_t result = __display_bus_run_seq(self, false, false, seq, NULL);
            DBUS_PIN_DELAY();
            return result;
        } else {
            error(CODE_UNIMPLEMENTED, "No sequence defined for MODE: %u", mode);
        }
    }

    // if (self->driver->use_seq_for_pin_ops) {
    //     display_bus_seq_t seq = __get_seq(self, mode == self->driver->cmd_mode ? DBUS_SEQ_CMD_MODE : DBUS_SEQ_DATA_MODE);
    //     if (seq != NULL) {
    //         code_t result = __display_bus_run_seq(self, false, false, seq, NULL);
    //         DBUS_PIN_DELAY();
    //         return result;
    //     } else {
    //         error(CODE_UNIMPLEMENTED, "No sequence defined for MODE");
    //     }
    // }

    // if (self->interface == DISPLAY_BUS_INTERFACE_SPI4) {
    //     if (DBUS_PIN_DC != NULL) {
    //         DBUS_PIN_DC->value.set(DBUS_PIN_DC, mode);
    //         DBUS_PIN_DELAY();
    //         return CODE_SUCCESS;
    //     }
    // }

    return CODE_UNIMPLEMENTED;
}

// static code_t __display_bus_cmd_mode(display_bus_t *self) {
//     return display_bus_set_mode(self, self->driver->cmd_mode);
// }

// TODO: not sure why we have an explicit function to set data_mode and not others? 
// should we add cmd_mode and args_mode functions too for consistency? or remove this and just use set_mode?
static code_t __display_bus_data_mode(display_bus_t *self) {
    if (self->custom_interface != NULL && self->custom_interface->data_mode != NULL) {
        if (self->custom_interface->data_mode(self) == CODE_SUCCESS) {
            return CODE_SUCCESS;
        }
    }

    return display_bus_set_mode(self, DBUS_MODE_DATA);
}

static code_t __display_bus_write_bytes(display_bus_t *self, dbus_mode_t mode, void *data, len_t len) {
    if (data == NULL || len == 0) {
        return CODE_NO_DATA;
    }

    if (self->interface == DISPLAY_BUS_INTERFACE_SPI4 ||
        self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
        // this was moved above the custom_interface handling because if the custom interface
        // relies on the SPI CS behavior, it needs to be set before the custom interface is called
        // e.g. pio_display_bus_interface_spi4
        // spi_slave_t *slave = (spi_slave_t *)self->impl;
        // TODO: this should be handled by spi_bus_set_target now...
        // __display_bus_select(self, true);
    }

    if (self->custom_interface != NULL && self->custom_interface->write_bytes != NULL) {
        if (self->custom_interface->write_bytes(self, data, len) == CODE_SUCCESS) {
            // TODO: this leaves the CS pin selected. but if we deselect it here, it will deselect
            // before the custom interface has a chance to write the data. need to figure out a way
            // to handle this. maybe the custom interface should handle the CS pin selection/deselection

            // if we deselect the CS here, any custom interface that relies on the CS pin being selected
            // will fail, e.g. pio_display_bus_interface_spi4
            // __display_bus_select(self, false);
            return CODE_SUCCESS;
        }
    }

    if (self->interface == DISPLAY_BUS_INTERFACE_CUSTOM) {
        return CODE_UNHANDLED;
#if OS_CAPS(IO_SPI)
    } else if (self->interface == DISPLAY_BUS_INTERFACE_SPI4 ||
        self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
        spi_slave_t *slave = (spi_slave_t *)self->impl;
        try_fail(__display_bus_select(self, true));

#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
    if (self->log != NULL) {
        char *mode_str = NULL;
        if (mode == DBUS_MODE_CMD) {
            mode_str = "CMD";
        } else if (mode == DBUS_MODE_DATA) {
            mode_str = "DATA";
        } else if (mode == DBUS_MODE_ARGS) {
            mode_str = "ARGS";
        } else if (mode == DBUS_MODE_RAW) {
            mode_str = "RAW";
        } else {
            mode_str = "UNKNOWN";
        }
        char *protocol_str = NULL;
        if (self->interface == DISPLAY_BUS_INTERFACE_SPI4 ||
        self->interface == DISPLAY_BUS_INTERFACE_SPI3) {
            protocol_str = "SPI";
        } else if (self->interface == DISPLAY_BUS_INTERFACE_I2C) {
            protocol_str = "I2C";
        } else if (self->interface == DISPLAY_BUS_INTERFACE_CUSTOM) {
            protocol_str = "CUSTOM";
        } else {
            protocol_str = "UNKNOWN";
        }
        len_t chunk_size = MIN(32 + (len * 5), self->log->config.max_msg_len);
        len_t bytes_per_chunk = (chunk_size - 32) / 5;
        char data_str[chunk_size];
        char *p = data_str;

        

#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 1
        if (len > bytes_per_chunk) {
            p += sprintf(p, "    %s write %s[0-%d]: ", protocol_str, mode_str, bytes_per_chunk);
        } else {
            p += sprintf(p, "    %s write %s[%d]: ", protocol_str, mode_str, len);
        }

        for (len_t i = 0; i < len; i++) {
            if (p - data_str >= self->log->config.max_msg_len - 5) {
                data_str[p - (char *)data_str - 1] = '\0';
                component_debug(self->log, data_str);
                p = data_str;
                p += sprintf(p, "    %s write %s[%d-%d]: ", protocol_str, mode_str, i , MIN(i + bytes_per_chunk - 1, len));
            }

            p += snprintf(p - 1, 8, "0x%02X ", ((byte_t *)data)[i]);
        }
#else
        p += sprintf(p, "    %s write %s[%d]", protocol_str, mode_str, len);

        if (len <= 8) {
            for (len_t i = 0; i < len; i++) {
                p += snprintf(p - 1, 8, ": 0x%02X ", ((byte_t *)data)[i]);
            } 
        }
#endif
        data_str[p - (char *)data_str - 1] = '\0';
        component_debug(self->log, data_str);
    }
#endif

        try_fail(slave->bus->stream.write(&slave->bus->stream, data, len));
        try_fail(__display_bus_select(self, false));
#endif
#if OS_CAPS(IO_I2C)
    } else if (self->interface == DISPLAY_BUS_INTERFACE_I2C) {
        i2c_dev_t *i2c_dev = (i2c_dev_t *)self->impl;
        try_fail(i2c_dev->stream.write(&i2c_dev->stream, data, len));
#endif
    } else {
        return error(CODE_UNIMPLEMENTED, "Unsupported display_bus_interface type: %u", self->interface);
    }

    return CODE_SUCCESS;
}

static code_t __display_bus_write_cmd(display_bus_t *self, void *cmd, len_t len) {
    if (self->custom_interface != NULL && self->custom_interface->write_cmd != NULL) {
        if (self->custom_interface->write_cmd(self, cmd, len) == CODE_SUCCESS) {
            return CODE_SUCCESS;
        }
    }

    display_bus_set_mode(self, DBUS_MODE_CMD);
    // display_bus_set_mode(self, (self->driver->dbus_cad & 0b100) > 0);
    if (self->driver->mode_change.mode_change_type == DBUS_MODE_CHANGE_TYPE_BYTE &&
        self->driver->mode_change.bytes.cmd_mode_byte.has_value) {
        if (len > 1) {
            warn("display_bus_write_cmd: len > 1 but mode_change_type is BYTE. only the first byte will be sent as the command byte.");
        }

        byte_t tmp[len + 1];
        tmp[0] = self->driver->mode_change.bytes.cmd_mode_byte.value;
        MEMCPY(&tmp[1], cmd, len);
        return __display_bus_write_bytes(self, DBUS_MODE_CMD, tmp, len + 1);
    } else {
        return __display_bus_write_bytes(self, DBUS_MODE_CMD, cmd, len);
    }
}

static code_t __display_bus_write_cmd_byte(display_bus_t *self, byte_t cmd) {
    // if (self->custom_interface != NULL && self->custom_interface->write_cmd_byte != NULL) {
    //     if (self->custom_interface->write_cmd_byte(self, cmd) == CODE_SUCCESS) {
    //         return CODE_SUCCESS;
    //     }
    // }

    // display_bus_set_mode(self, DBUS_MODE_CMD);
    return __display_bus_write_cmd(self, &cmd, 1);
}

static code_t __display_bus_write_raw(display_bus_t *self, void *raw, len_t len) {
    if (self->custom_interface != NULL && self->custom_interface->write_raw != NULL) {
        if (self->custom_interface->write_raw(self, raw, len) == CODE_SUCCESS) {
            return CODE_SUCCESS;
        }
    }

    return __display_bus_write_bytes(self, DBUS_MODE_RAW, raw, len);
}

static code_t __display_bus_write_raw_byte(display_bus_t *self, byte_t raw) {
    // if (self->custom_interface != NULL && self->custom_interface->write_raw_byte != NULL) {
    //     if (self->custom_interface->write_raw_byte(self, raw) == CODE_SUCCESS) {
    //         return CODE_SUCCESS;
    //     }
    // }

    return __display_bus_write_raw(self, &raw, 1);
}

code_t display_bus_write_data(display_bus_t *self, void *data, len_t len) {
    if (data == NULL || len == 0) {
        return CODE_NO_DATA;
    }
    
#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
    component_info(self->log, "DBUS: BEGIN_DATA[len=%u]", len);
#endif
    if (self->custom_interface != NULL && self->custom_interface->write_data != NULL) {
        if (self->custom_interface->write_data(self, data, len) == CODE_SUCCESS) {
            return CODE_SUCCESS;
        }
    }

    display_bus_set_mode(self, DBUS_MODE_DATA);
    // display_bus_set_mode(self, (self->driver->dbus_cad & 0b001) > 0);

    code_t result;

    if (self->driver->mode_change.mode_change_type == DBUS_MODE_CHANGE_TYPE_BYTE && 
        self->driver->mode_change.bytes.data_mode_byte.has_value) {
        if (len > 1) {
            warn("__display_bus_write_args: len > 1 but mode_change_type is BYTE. only the first byte will be sent as the command byte.");
        }

        byte_t tmp[len + 1];
        tmp[0] = self->driver->mode_change.bytes.data_mode_byte.value;
        MEMCPY(&tmp[1], data, len);
        result = __display_bus_write_bytes(self, DBUS_MODE_CMD, tmp, len + 1);
    } else {
        result = __display_bus_write_bytes(self, DBUS_MODE_DATA, data, len);
    }
    
#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
    component_info(self->log, "DBUS: END_DATA[len=%u]", len);
#endif
    return result;
}

static code_t __display_bus_write_data_byte(display_bus_t *self, byte_t data) {
    // if (self->custom_interface != NULL && self->custom_interface->write_data_byte != NULL) {
    //     if (self->custom_interface->write_data_byte(self, data) == CODE_SUCCESS) {
    //         return CODE_SUCCESS;
    //     }
    // }

    return display_bus_write_data(self, &data, 1);
}

static code_t __display_bus_write_args(display_bus_t *self, void *args, len_t len) {
    if (self->custom_interface != NULL && self->custom_interface->write_args != NULL) {
        if (self->custom_interface->write_args(self, args, len) == CODE_SUCCESS) {
            return CODE_SUCCESS;
        }
    }

    display_bus_set_mode(self, DBUS_MODE_ARGS);
    // display_bus_set_mode(self, (self->driver->dbus_cad & 0b010) > 0);

    if (self->driver->mode_change.mode_change_type == DBUS_MODE_CHANGE_TYPE_BYTE && 
        self->driver->mode_change.bytes.args_mode_byte.has_value) {
        if (len > 1) {
            warn("__display_bus_write_args: len > 1 but mode_change_type is BYTE. only the first byte will be sent as the command byte.");
        }

        byte_t tmp[len + 1];
        tmp[0] = self->driver->mode_change.bytes.args_mode_byte.value;
        MEMCPY(&tmp[1], args, len);
        return __display_bus_write_bytes(self, DBUS_MODE_CMD, tmp, len + 1);
    } else {    
        return __display_bus_write_bytes(self, DBUS_MODE_ARGS, args, len);
    }
}

static code_t __display_bus_write_arg(display_bus_t *self, byte_t arg) {
    // if (self->custom_interface != NULL && self->custom_interface->write_arg != NULL) {
    //     if (self->custom_interface->write_arg(self, arg) == CODE_SUCCESS) {
    //         return CODE_SUCCESS;
    //     }
    // }

    return __display_bus_write_args(self, &arg, 1);
}


code_t display_bus_reset(display_bus_t *self) {
    if (self->custom_interface != NULL && self->custom_interface->reset != NULL) {
        if (self->custom_interface->reset(self) == CODE_SUCCESS) {
            return CODE_SUCCESS;
        }
    }

    display_bus_seq_t seq = __get_seq(self, DBUS_SEQ_RESET);
    if (seq != NULL) {
        return display_bus_run_seq(self, seq, NULL);
    }

    return CODE_UNIMPLEMENTED;
}

static code_t __display_bus_run_seq(display_bus_t *self, bool select, bool deselect, display_bus_seq_t seq, byte_t *data_args) {
    if (seq == NULL) {
        return error(CODE_NULL_REF, "display_bus_seq_t is NULL");
    }

#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
    const char *seq_name = __get_seq_name(self, seq);
    component_info(self->log, "DBUS: BEGIN_SEQ[%s]", seq_name ? seq_name : "unknown");
#endif
    
    code_t result = CODE_SUCCESS;
    len_t i = 0;
    len_t in;
    len_t in_start;
    len_t vargs_len = 0;
    const byte_t *vargs_src = NULL;
    len_t *vargs_index = NULL;

    if (seq[i] != DBUS_OP_BEGIN_SEQ) {
        return error(CODE_UNIMPLEMENTED, "expected DBUS_OP_BEGIN_SEQ operation: %u", seq[i]);
    }

    // if (select) {
    //     result = __display_bus_select(self, true);
    //     validate(result == CODE_SUCCESS || result == CODE_UNIMPLEMENTED);
    // }

    
    byte_t cmd = seq[++i];

    while (cmd != DBUS_OP_END_SEQ || vargs_len > 0) {
        if (vargs_len > 0) {
            if (vargs_src == NULL) {
                return error(CODE_NULL_REF, "arg_src is NULL while vargs_len > 0");
                // vargs_src = (byte_t *)seq;
            }
            __display_bus_write_arg(self, vargs_src[*vargs_index]);
            (*vargs_index)++;
            // __display_bus_write_arg(self, seq[i]);
            vargs_len--;

            if (vargs_len == 0) {
                vargs_src = NULL;
                vargs_index = NULL;
                cmd = seq[i];
            }
        } else {
            switch (cmd) {
                case DBUS_OP_RAW:
                    __display_bus_write_raw_byte(self, seq[++i]);
                    break;
                case DBUS_OP_CMD:
                    __display_bus_write_cmd_byte(self, seq[++i]);
                    break;
                case DBUS_OP_DATA:
                    __display_bus_write_data_byte(self, seq[++i]);
                    break;
                case DBUS_OP_VDATA:
                    __display_bus_data_mode(self);
                    vargs_len = seq[++i];
                    display_bus_write_data(self, (byte_t *)(seq + ++i), vargs_len);
                    i += vargs_len;
                    vargs_len = 0;
                    break;
                case DBUS_OP_ARG:
                    __display_bus_write_arg(self, seq[++i]);
                    break;
                case DBUS_OP_VARGS:
                    vargs_len = seq[++i];
                    vargs_src = seq;
                    vargs_index = &i;
                    break;
                case DBUS_OP_IN_ARG:
                    in = seq[++i];
                    __display_bus_write_arg(self, data_args[in]);
                    break;
                case DBUS_OP_IN_VARGS:
                    // TODO: this assumes we always start from 0, which means there can only
                    // be one IN_VARGS per seq...
                    in_start = seq[++i];
                    vargs_len = seq[++i];
                    cmd = seq[++i];

                    __display_bus_write_cmd_byte(self, cmd); 

                    in = 0;
                    vargs_index = &in;
                    vargs_src = data_args + in_start;
                    break;
                case DBUS_OP_DLY:
#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
                    component_debug(self->log, "DBUS: DELAY[%u ms]", seq[i + 1]);
#endif
                    sleep_ms(seq[++i]);
                    break;
                case DBUS_OP_DLY_IV:
#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
                    component_debug(self->log, "DBUS: DELAY[%u ms]", data_args[seq[i + 1]]);
#endif
                    sleep_ms(data_args[seq[++i]]);
                    break;
                case DBUS_OP_PIN_HIGH:
                    i++;
#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0

                    component_debug(self->log, "DBUS: PIN_HIGH[%s]", __get_pin_name(self, seq[i]));
#endif
                    self->pins[seq[i]]->value.set(self->pins[seq[i]], true);
                    break;
                case DBUS_OP_PIN_LOW:
                    i++;
#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
                    component_debug(self->log, "DBUS: PIN_LOW[%s]", __get_pin_name(self, seq[i]));
#endif
                    self->pins[seq[i]]->value.set(self->pins[seq[i]], false);
                    break;
                case DBUS_OP_PIN_ACTIVE:
#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
                    component_debug(self->log, "DBUS: PIN_ACTIVE[%s]", __get_pin_name(self, seq[i + 1]));
#endif
                    io_pin_set_active(self->pins[seq[++i]], true);
                    break;
                case DBUS_OP_PIN_INACTIVE:
#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
                    component_debug(self->log, "DBUS: PIN_INACTIVE[%s]", __get_pin_name(self, seq[i + 1]));
#endif
                    io_pin_set_active(self->pins[seq[++i]], false);
                    break;
                case DBUS_OP_RUN_SEQ:
#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
                    component_debug(self->log, "DBUS: SUB_SEQ[%u]", seq[i + 1]);
#endif
                    result = __display_bus_run_seq(self, false, false, __get_seq(self, seq[++i]), data_args);
                    validate(result == CODE_SUCCESS);
                    break;
                default:
                    return error(CODE_UNIMPLEMENTED, "Unsupported display_bus_seq_t operation: %u", cmd);
            }
            cmd = seq[++i];
        }
    }

    // if (deselect) {
    //     result = __display_bus_select(self, false);
    //     validate(result == CODE_SUCCESS || result == CODE_UNIMPLEMENTED);
    // }

#if CFG_IC_DISPLAYS_DBUS_SEQUENCE_LOG_LEVEL > 0
    component_info(self->log, "DBUS: END_SEQ[%s]", seq_name ? seq_name : "unknown");
#endif

    return CODE_SUCCESS;
}

code_t display_bus_run_seq(display_bus_t *self, display_bus_seq_t seq, byte_t *data_args) {
    if (self->custom_interface != NULL && self->custom_interface->run_seq != NULL) {
        if (self->custom_interface->run_seq(self, seq, data_args) == CODE_SUCCESS) {
            return CODE_SUCCESS;
        }
    }

    return __display_bus_run_seq(self, true, true, seq, data_args);
}

#endif