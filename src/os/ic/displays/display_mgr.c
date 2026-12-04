#include "t3/ic/displays/display_mgr.h"
#include "t3/ic/displays/ssd1306.h"
#include "t3/ic/displays/ssd1309.h"
#include "t3/ic/displays/ssd1351.h"
#include "t3/ic/displays/st7735.h"
#include "t3/ic/displays/st7789v2.h"


#if OS_CAPS(IC_DISPLAY_MGR)

#define __ensure_component(_type, _component, _allocd) \
    bool _allocd = false; \
    if (_component == NULL) { \
        _component = MALLOC0(sizeof(_type)); \
        validate_alloc(_component); \
        _allocd = true; \
    } else { \
        _allocd = false; \
    }

#define __revert_component(_component, _allocd) \
    if (_allocd) { \
        FREE(_component); \
    }


static code_t __display_mgr_add_display(display_mgr_t *self, display_t *display, managed_display_config_t *config) {
    validatec(self != NULL && display != NULL, CODE_NULL_REF);

    managed_display_t *managed_display = MALLOC0(sizeof(managed_display_t));
    validate_alloc(managed_display);

    managed_display->display = display;
    managed_display->display_impl = display->impl;
#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)
    managed_display->frame_buf = NULL;

    if (config->frame_buf.type != FRAME_BUF_INIT_TYPE_NONE) {
        frame_buf_config_t *fb_cfg = &config->frame_buf.config;
        if (fb_cfg == NULL) {
            fb_cfg = &FRAME_BUF_CONFIG();
        }

        fb_cfg->display = display;
        fb_cfg->rotation = display_get_rotation(display);

        ibuf_t *ibuf = NULL;

        if (config->frame_buf.type == FRAME_BUF_INIT_TYPE_INST) {
            validatecs(config->frame_buf.init_args.buf != NULL, CODE_INVALID_PARAM, "__display_mgr_add_display: config->frame_buf.type == FRAME_BUF_INIT_TYPE_INST but frame_buf_init_args.inst is NULL");
            managed_display->frame_buf = config->frame_buf.init_args.inst;
        } else if (config->frame_buf.type == FRAME_BUF_INIT_TYPE_ALLOC) {
            managed_display->frame_buf = MALLOC0(sizeof(frame_buf_t));
            validate_alloc(managed_display->frame_buf);
        } else if (config->frame_buf.type == FRAME_BUF_INIT_TYPE_BUF) {
            validatecs(config->frame_buf.init_args.buf != NULL, CODE_INVALID_PARAM, "__display_mgr_add_display: config->frame_buf.type == FRAME_BUF_INIT_TYPE_BUF but frame_buf_init_args.buf is NULL");
            ibuf = config->frame_buf.init_args.buf;
        } else if (config->frame_buf.type == FRAME_BUF_INIT_TYPE_MEMBLOCK) {
            validatecs(!MEMBLOCK_IS_EMPTY(config->frame_buf.init_args.memblock), CODE_INVALID_PARAM, "__display_mgr_add_display: config->frame_buf.type == FRAME_BUF_INIT_TYPE_MEMBLOCK but frame_buf_init_args.memblock is empty");
            ibuf = ibuf_from_memblock(config->frame_buf.init_args.memblock, DATATYPE_BYTE, false);
            validatecs(ibuf != NULL, CODE_INVALID_PARAM, "__display_mgr_add_display: failed to create ibuf from memblock for frame buffer");
        } else {
            error(CODE_INVALID_PARAM, "__display_mgr_add_display: invalid frame_buf_init_type_t: %d", config->frame_buf.type);
            FREE(managed_display);
            return CODE_INVALID_PARAM;
        }

        if (ibuf != NULL) {
            if (fb_cfg->buffers[0] == NULL) {
                fb_cfg->buffers[0] = ibuf;
            } else if (fb_cfg->buffers[1] == NULL) {
                fb_cfg->buffers[1] = ibuf;
                fb_cfg->double_buffer = true;
            } else {
                error(CODE_INVALID_PARAM, "Too many buffers provided for frame_buf init");
                FREE(managed_display);
                return CODE_INVALID_PARAM;
            }
        }

        if (managed_display->frame_buf == NULL) {
            managed_display->frame_buf = MALLOC0(sizeof(frame_buf_t));
            validate_alloc(managed_display->frame_buf);
        }

        if_not_try(display->init_frame_buf(display, managed_display->frame_buf, fb_cfg)) {
            FREE(managed_display);
            return _os_code;
        }
    }
#endif

    return arraylist_add(&self->displays, managed_display);
}

static code_t __init_spi(display_mgr_t *self, managed_display_config_t *config) {
    validatec(config != NULL, CODE_NULL_REF);

    display_mgr_bus_config_t *bus_config = &config->bus_config;
    display_mgr_spi_config_t *spi_config = &bus_config->spi;

    validatec(self != NULL && bus_config != NULL, CODE_NULL_REF);
    validatec(bus_config->bus_type == DISPLAY_MGR_BUS_TYPE_SPI, CODE_INVALID_STATE);
    validatec(bus_config->spi.inst_num != INST_NUM_INVALID &&
        bus_config->spi.sck != INST_NUM_INVALID && 
        bus_config->spi.mosi != INST_NUM_INVALID, CODE_INVALID_INST);

    board_t *board = board_get_local();
    spi_bus_t *spi = spi_config->bus;
    if (spi == NULL) {
        spi = board_get_spi(board, bus_config->spi.inst_num);
    }
    validate_not_null(spi);

    spi_master_t *master = spi_config->master;
    if (master == NULL && spi->local_device.mode == SPI_MODE_MASTER ) {
        master = spi->local_device.master;
    }
    validate_not_null(master);
    spi_config->master = master;

    // try_fail(spi_device_master_init(&spi->local_device, spi, spi_config->master));

    io_pin_t *sck = board_get_pin(board, spi_config->sck, bus_config->pin_num_scheme);
    io_pin_t *mosi = board_get_pin(board, spi_config->mosi, bus_config->pin_num_scheme);

    validatec(mosi != NULL && sck != NULL, CODE_INVALID_INST);

    io_pin_t *miso = NULL;
    io_pin_t *cs = NULL;
    spi_device_t *slave_dev = spi_config->slave_device;
    if (slave_dev == NULL) {
        warn("SPI slave device not specified, creating a new one");
        slave_dev = spi_device_create(spi);
        validate_alloc(slave_dev);
    }
    validate_not_null(slave_dev);
    spi_config->slave_device = slave_dev;

    spi_slave_t *slave = spi_config->slave;
    if (slave == NULL && slave_dev->slave != NULL) {
        slave = slave_dev->slave;
    }
    validate_not_null(slave);
    spi_config->slave = slave;

    // try_fail(spi_device_slave_init(slave_dev, spi, slave)); 
    
    if (spi_config->miso != INST_NUM_INVALID) {
        miso = board_get_pin(board, spi_config->miso, bus_config->pin_num_scheme);
    }
    if (spi_config->cs != INST_NUM_INVALID) {
        cs = board_get_pin(board, spi_config->cs, bus_config->pin_num_scheme);
    }

    if_not_try_seq(
        spi_bus_activate_master(spi, master, sck, mosi, miso, SPI_MASTER_FLAG_AUTO_SET_TARGET),
        spi_slave_init(slave, spi, slave_dev, cs, spi_config->cs_active_mode, 
            SPI_SLAVE_FLAG_NONE, "display_spi_slave", config->display_config.bus_params.serial_config),
        spi_master_add_slave(master, slave)
    ) {
        if (sck != NULL) {
            board_release_pin(board, spi_config->sck, bus_config->pin_num_scheme);
        }
        if (mosi != NULL) {
            board_release_pin(board, spi_config->mosi, bus_config->pin_num_scheme);
        }
        if (miso != NULL) {
            board_release_pin(board, spi_config->miso, bus_config->pin_num_scheme);
        }
        if (cs != NULL) {
            board_release_pin(board, spi_config->cs, bus_config->pin_num_scheme);
        }
        return error(_os_code, "failed to initialize SPI bus or slave");
    }

    config->display_config.bus_params.interface = DISPLAY_BUS_INTERFACE_SPI4;
    config->display_config.bus_params.pins[DBUS_PINS_SPI4_CS] = cs;

#if OS_CAPS(IO_DMA)
    if (config->frame_buf.type != FRAME_BUF_INIT_TYPE_NONE && config->frame_buf.config.dma_config.use_dma) {
        if (config->frame_buf.config.dma_config.dest_type < DMA_PERIPH_SPI_DEVICE || config->frame_buf.config.dma_config.dest_type > DMA_PERIPH_SPI_MASTER) {
            if (config->frame_buf.config.dma_config.dest_type != DMA_PERIPH_NONE &&
                config->frame_buf.config.dma_config.dest_type != DMA_PERIPH_UNKNOWN) {
                warn("DMA destination type for SPI display frame buffer is specified but not DMA_PERIPH_SPI_SLAVE_INST_NUM, this may lead to unintended behavior");
            } else {
                config->frame_buf.config.dma_config.dest_type = DMA_PERIPH_SPI_DEVICE;
                config->frame_buf.config.dma_config.dest = slave_dev;    
            }
        } 
    }
#endif

    return CODE_SUCCESS;
}

static code_t __init_i2c(display_mgr_t *self, managed_display_config_t *config) {
    validatec(config != NULL, CODE_NULL_REF);

    display_mgr_bus_config_t *bus_config = &config->bus_config;

    validatec(self != NULL && bus_config != NULL, CODE_NULL_REF);
    validatec(bus_config->bus_type == DISPLAY_MGR_BUS_TYPE_I2C, CODE_INVALID_STATE);
    display_mgr_i2c_config_t *i2c_config = &bus_config->i2c;
    board_t *board = board_get_local();

    i2c_bus_t *bus = i2c_config->bus;
    if (bus == NULL) {
        validatec(i2c_config->inst_num != INST_NUM_INVALID, CODE_INVALID_INST);
        bus = board_get_i2c(board, i2c_config->inst_num);
    }
    validatec(bus != NULL, CODE_INVALID_INST);
    i2c_config->bus = bus;

    // an I2C bus is often shared, so it may be running already. then its master is
    // the one to use, whatever the config holds.
    i2c_master_t *master = i2c_config->master;
    bool master_allocd = false;
    if (i2c_bus_is_master(bus)) {
        if (master != NULL && master != bus->local_device.master) {
            warn("i2c%u already has a master, the one in the display config is not used", bus->inst_num);
        }
        master = bus->local_device.master;
    } else if (master == NULL) {
        master = MALLOC0(sizeof(i2c_master_t));
        validate_alloc(master);
        master_allocd = true;
    }
    i2c_config->master = master;

    // pins that are not given are left to the bus: the ones it already has, or the
    // port's defaults for the instance. the bus claims them when it is activated.
    io_pin_t *scl = NULL;
    io_pin_t *sda = NULL;
    if (i2c_config->scl != INST_NUM_INVALID) {
        scl = board_get_pin(board, i2c_config->scl, bus_config->pin_num_scheme);
        validatec(scl != NULL, CODE_INVALID_INST);
    }
    if (i2c_config->sda != INST_NUM_INVALID) {
        sda = board_get_pin(board, i2c_config->sda, bus_config->pin_num_scheme);
        validatec(sda != NULL, CODE_INVALID_INST);
    }

    __ensure_component(i2c_slave_t, i2c_config->slave, slave_allocd);
    i2c_slave_t *slave = i2c_config->slave;

    // the bus speed the display wants is set by the display bus (display_bus.c), once
    // it knows the driver. until then the slave has the config given here, or the default.
    if_not_try_seq(
        i2c_bus_activate_master(bus, master, scl, sda, I2C_MASTER_FLAG_AUTO_SET_TARGET),
        i2c_slave_init(slave, bus, i2c_config->slave_device, i2c_config->addr, i2c_config->flags,
            "display_i2c_slave", config->display_config.bus_params.serial_config),
        i2c_master_add_slave(master, slave)
    ) {
        code_t result = _os_code;
        __revert_component(i2c_config->slave, slave_allocd);
        if (slave_allocd) {
            i2c_config->slave = NULL;
        }
        if (master_allocd && bus->local_device.master != master) {
            FREE(master);
            i2c_config->master = NULL;
        }
        return error(result, "failed to initialize i2c%u or the display's slave device on it", bus->inst_num);
    }

    i2c_config->slave_device = slave->device;

    // a display that doesn't answer is the most likely problem at this point (wrong
    // address, wiring, no power), and it is much easier to read here than as a failed
    // write in the middle of the init sequence.
    if_not_try(i2c_slave_probe(slave)) {
        code_t result = _os_code;
        i2c_slave_dispose(slave);
        __revert_component(i2c_config->slave, slave_allocd);
        if (slave_allocd) {
            i2c_config->slave = NULL;
        }
        return error(result, "no display answered on i2c%u at address 0x%02x (SCL=GPIO%u, SDA=GPIO%u)", bus->inst_num,
            i2c_config->addr, bus->scl->pin_nums.gpio, bus->sda->pin_nums.gpio);
    }

    config->display_config.bus_params.interface = DISPLAY_BUS_INTERFACE_I2C;

    if (i2c_config->rst != INST_NUM_INVALID) {
        io_pin_t *rst = board_get_pin(board, i2c_config->rst, bus_config->pin_num_scheme);
        validatec(rst != NULL, CODE_INVALID_INST);
        config->display_config.bus_params.pins[DBUS_PINS_RST] = rst;
    }

#if OS_CAPS(IO_DMA)
    if (config->frame_buf.type != FRAME_BUF_INIT_TYPE_NONE && config->frame_buf.config.dma_config.use_dma) {
        if (config->frame_buf.config.dma_config.dest_type != DMA_PERIPH_I2C) {
            if (config->frame_buf.config.dma_config.dest_type != DMA_PERIPH_NONE &&
                config->frame_buf.config.dma_config.dest_type != DMA_PERIPH_UNKNOWN) {
                warn("DMA destination type for I2C display frame buffer is specified but not DMA_PERIPH_I2C, this may lead to unintended behavior");
            } else {
                config->frame_buf.config.dma_config.dest_type = DMA_PERIPH_I2C;
                config->frame_buf.config.dma_config.dest = slave;
            }
        } 
    }
#endif

    return CODE_SUCCESS;
}

#if HAL_CAPS(PIO)
// TODO: fix pio display options
static code_t __init_pio(display_mgr_t *self, display_mgr_bus_config_t *bus_config) {
    try_fail(rp2_pio_display_bus_interface_spi4(&pio_display_interface,
        board_get_pin(sys.board, DISPLAY_PIN_SCK(disp_num), PIN_NUM_SCHEME_GPIO),
        board_get_pin(sys.board, DISPLAY_PIN_MOSI(disp_num), PIN_NUM_SCHEME_GPIO), 
        1.0F));
    custom_display_interface = &pio_display_interface.display_interface;
}
#endif


#if OS_CAPS(IC_DISPLAYS_SSD1306)
code_t display_mgr_add_ssd1306_i2c(display_mgr_t *self, managed_display_config_t *config) {
    validatec(self != NULL && config != NULL, CODE_NULL_REF);
    board_t *board = board_get_local();
    config->bus_config.bus_type = DISPLAY_MGR_BUS_TYPE_I2C;

    try_fail(__init_i2c(self, config));

    __ensure_component(display_t, config->display, display_allocd);

    config->display_config.rotation = config->rotation;

    if_not_try(ssd1306_init_i2c(config->display, 
        config->bus_config.i2c.slave, &config->display_config)) {
        __revert_component(config->display, display_allocd);
        return error(_os_code, "failed to initialize ssd1306 i2c");
    }

    return __display_mgr_add_display(self, config->display, config);
}
#endif

#if OS_CAPS(IC_DISPLAYS_SSD1309)
code_t display_mgr_add_ssd1309_spi(display_mgr_t *self, managed_display_config_t *config) {
    validatec(self != NULL && config != NULL, CODE_NULL_REF);
    board_t *board = board_get_local();

    SET_IF_NULL(config->display_config.bus_params.pins[DBUS_PINS_SPI4_DC],
        board_get_pin(board, config->bus_config.spi.dc, config->bus_config.pin_num_scheme));
    SET_IF_NULL(config->display_config.bus_params.pins[DBUS_PINS_RST],
        board_get_pin(board, config->bus_config.spi.rst, config->bus_config.pin_num_scheme));

    io_pin_t *dc = config->display_config.bus_params.pins[DBUS_PINS_SPI4_DC];
    io_pin_t *rst = config->display_config.bus_params.pins[DBUS_PINS_RST];
    validatec(dc != NULL && rst != NULL, CODE_NULL_REF);

    try_fail(__init_spi(self, config));

    __ensure_component(display_t, config->display, display_allocd);

    config->display_config.rotation = config->rotation;
    config->display_config.resolution = config->resolution;
    config->display_config.color_mode = config->color_mode;

    // without a clock from the caller the slave keeps the serial default (115200 Hz),
    // which makes one 128x64 frame take 85 ms. use the controller's maximum instead.
    if (config->display_config.bus_params.baudrate == 0 && config->display_config.bus_params.serial_config == NULL) {
        config->display_config.bus_params.baudrate = display_driver_ssd1309.max_speed_hz;
    }

    if_not_try(display_init_spi4(config->display, &display_driver_ssd1309, config->bus_config.spi.slave, dc, rst,
        &config->display_config)) {
        code_t result = _os_code;
        __revert_component(config->display, display_allocd);
        return error(result, "failed to initialize ssd1309 spi display");
    }

    return __display_mgr_add_display(self, config->display, config);
}
#endif

#if OS_CAPS(IC_DISPLAYS_SSD1351)
code_t display_mgr_add_ssd1351_spi(display_mgr_t *self, managed_display_config_t *config) {
    validatec(self != NULL && config != NULL, CODE_NULL_REF);
    board_t *board = board_get_local();

    io_pin_t *dc = board_claim_pin(board, config->bus_config.spi.dc, config->bus_config.pin_num_scheme);
    validatec(dc != NULL, CODE_NULL_REF);
    io_pin_t *rst = board_claim_pin(board, config->bus_config.spi.rst, config->bus_config.pin_num_scheme);

    __ensure_component(display_t, config->display, display_allocd);
    
    try_fail(__init_spi(self, config));

    if_not_try(display_init_spi4(config->display, &display_driver_ssd1351, config->bus_config.spi.slave, 
        dc, rst, &DISPLAY_CONFIG(
            .rotation = config->rotation, 
            .resolution = config->resolution,
            .color_mode = config->color_mode
    ))) {
        __revert_component(config->display, display_allocd);
        return error(_os_code, "failed to initialize ssd1351 spi");
    }

    return __display_mgr_add_display(self, config->display, config);
}
#endif

#if OS_CAPS(IC_DISPLAYS_ST7735)
code_t display_mgr_add_st7735_spi(display_mgr_t *self, managed_display_config_t *config) {
    validatec(self != NULL && config != NULL, CODE_NULL_REF);
    board_t *board = board_get_local();

    io_pin_t *dc = board_claim_pin(board, config->bus_config.spi.dc, config->bus_config.pin_num_scheme);
    validatec(dc != NULL, CODE_NULL_REF);
    io_pin_t *rst = board_claim_pin(board, config->bus_config.spi.rst, config->bus_config.pin_num_scheme);
    io_pin_t *blk = board_claim_pin(board, config->bus_config.spi.blk, config->bus_config.pin_num_scheme);

    __ensure_component(display_t, config->display, display_allocd);

    try_fail(__init_spi(self, config));

    config->display_config.rotation = config->rotation;
    config->display_config.resolution = config->resolution;
    config->display_config.color_mode = config->color_mode;

    if_not_try(st7735_spi4_init(config->display, config->bus_config.spi.slave, dc, rst, blk, &config->display_config)) {
        __revert_component(config->display, display_allocd);
        return error(_os_code, "failed to initialize st7735 spi");
    }

    if (config->display->set_backlight != NULL) {
        config->display->set_backlight(config->display, 1.0);
    }

    return __display_mgr_add_display(self, config->display, config);
}
#endif

#if OS_CAPS(IC_DISPLAYS_ST7789v2)
code_t display_mgr_add_st7789v2_spi(display_mgr_t *self, managed_display_config_t *config) {
    validatec(self != NULL && config != NULL, CODE_NULL_REF);

    board_t *board = board_get_local();
    SET_IF_NULL(config->display_config.bus_params.pins[DBUS_PINS_SPI4_DC], 
        board_get_pin(board, config->bus_config.spi.dc, config->bus_config.pin_num_scheme));

    SET_IF_NULL(config->display_config.bus_params.pins[DBUS_PINS_RST], 
        board_get_pin(board, config->bus_config.spi.rst, config->bus_config.pin_num_scheme));

    __ensure_component(display_t, config->display, display_allocd);
    __ensure_component(st7789v2_t, config->display_impl, display_impl_allocd);

    try_fail(__init_spi(self, config));

    validate_not_null(config->display_config.bus_params.pins[DBUS_PINS_SPI4_DC]);
    io_pin_t *blk = board_get_pin(board, config->bus_config.spi.blk, config->bus_config.pin_num_scheme);

    config->display_config.rotation = config->rotation;
    config->display_config.resolution = config->resolution;
    config->display_config.color_mode = config->color_mode;
    
    if_not_try(st7789v2_spi4_init((st7789v2_t *)config->display_impl, config->display,
        config->bus_config.spi.slave, config->display_config.bus_params.pins[DBUS_PINS_SPI4_DC], 
        config->display_config.bus_params.pins[DBUS_PINS_RST], blk, &config->display_config)) {
        __revert_component(config->display, display_allocd);
        __revert_component(config->display_impl, display_impl_allocd);
        return error(_os_code, "Failed to initialize ST7789V2 spi display");
    }

    // display_init has already turned the backlight on, at display_config.backlight.level

    return __display_mgr_add_display(self, config->display, config);
}

#if HAL_CAPS(PIO)
// TODO: fix pio display options
static void display_mgr_add_st7789v2_pio(display_mgr_t *self, io_pin_t *dc, io_pin_t *rst, io_pin_t *cs, io_pin_t *blk, display_mgr_config_t *config) {
    io_pin_t *dc = board_get_pin(sys.board, DISPLAY_PIN_DC(disp_num), PIN_NUM_SCHEME_GPIO);
    io_pin_t *rst = board_get_pin(sys.board, DISPLAY_PIN_RST(disp_num), PIN_NUM_SCHEME_GPIO);
    io_pin_t *blk = NULL; // board_get_pin(sys.board, DISPLAY_PIN_BLK(disp_num), PIN_NUM_SCHEME_GPIO);

    if (__test_pio) {
        io_pin_t *cs = board_get_pin(sys.board, DISPLAY_PIN_CS(disp_num), PIN_NUM_SCHEME_GPIO);

        __init_pio(disp_num);
        display_config_t config = DISPLAY_CONFIG();
        config.rotation = DRAWING_SURFACE_ROTATION_90;
        config.resolution = &(size2_t){.width = 170, .height = 320};
        config.bus_params.interface = DISPLAY_BUS_INTERFACE_SPI4;
        config.bus_params.custom_interface = custom_display_interface;
        config.bus_params.pins = (io_pin_t*[DBUS_PINS_SPI4_COUNT]){0};
        config.bus_params.pins[DBUS_PINS_SPI4_DC] = dc;
        config.bus_params.pins[DBUS_PINS_SPI4_RST] = rst;
        config.bus_params.pins[DBUS_PINS_SPI4_CS] = cs;
        st7789v2 = st7789v2_create(&display_test_mod.display, dc, rst, blk, &config);
    } 
    else 
    {
        __init_spi(disp_num);
        st7789v2_spi4_init(&st7789v2, &display_test_mod.display, &spi_slave[disp_num], dc, rst, blk, 
            &DISPLAY_CONFIG(.rotation = DRAWING_SURFACE_ROTATION_90, .resolution = &(size2_t){.width = 170, .height = 320}));
    }
    
    // display_test_mod.display.set_backlight(&display_test_mod.display, 1.0);
}
#endif
#endif


code_t display_mgr_init(display_mgr_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    
    self->default_display = NULL;

    arraylist_config_t config = ARRAYLIST_CONFIG(
        .item_type.datatype = DATATYPE_PTR,
        .item_type.size_hint = sizeof(display_t *),
        .init_capacity = 4
    );
    try_fail(arraylist_init(&self->displays, &config));

    return CODE_SUCCESS;
}

code_t display_mgr_add_display(display_mgr_t *self, managed_display_config_t *config) {
    validatec(self != NULL && config != NULL, CODE_NULL_REF);
    code_t result = CODE_SUCCESS;

    switch (config->driver_type) {
#if OS_CAPS(IC_DISPLAYS_SSD1306)
        case DISPLAY_DRIVER_SSD1306:
            // Add SSD1306 display
            if (config->bus_config.bus_type == DISPLAY_MGR_BUS_TYPE_I2C) {
                result = display_mgr_add_ssd1306_i2c(self, config);
                break;
            } else {
                return error(CODE_INVALID_PARAM, "Unsupported bus type %d for SSD1306 display", config->bus_config.bus_type);
            }
#endif
#if OS_CAPS(IC_DISPLAYS_SSD1309)
        case DISPLAY_DRIVER_SSD1309:
            if (config->bus_config.bus_type == DISPLAY_MGR_BUS_TYPE_SPI) {
                result =  display_mgr_add_ssd1309_spi(self, config);
                break;
            } else {
                return error(CODE_INVALID_PARAM, "Unsupported bus type %d for SSD1309 display", config->bus_config.bus_type);
            }
#endif
#if OS_CAPS(IC_DISPLAYS_SSD1351)
        case DISPLAY_DRIVER_SSD1351:
            // Add SSD1351 display
            if (config->bus_config.bus_type == DISPLAY_MGR_BUS_TYPE_SPI) {
                result =  display_mgr_add_ssd1351_spi(self, config);
                break;
            } else {
                return error(CODE_UNIMPLEMENTED, "SSD1351 display support not yet implemented");
            }
#endif
#if OS_CAPS(IC_DISPLAYS_ST7735)
        case DISPLAY_DRIVER_ST7735:
            if (config->bus_config.bus_type == DISPLAY_MGR_BUS_TYPE_SPI) {
                result =  display_mgr_add_st7735_spi(self, config);
                break;
            } else {
                return error(CODE_INVALID_PARAM, "Unsupported bus type %d for ST7735 display", config->bus_config.bus_type);
            }
#endif
#if OS_CAPS(IC_DISPLAYS_ST7789v2)
        case DISPLAY_DRIVER_ST7789:
            if (config->bus_config.bus_type == DISPLAY_MGR_BUS_TYPE_SPI) {
                result =  display_mgr_add_st7789v2_spi(self, config);
                break;
#if HAL_CAPS(PIO)
            } else if (config->bus_config.bus_type == DISPLAY_MGR_BUS_TYPE_PIO) {
                result =  display_mgr_add_st7789v2_pio(self, config);
                break;
#endif
            } else {
                return error(CODE_INVALID_PARAM, "Unsupported bus type %d for ST7789v2 display", config->bus_config.bus_type);
            }
#endif
        default:
            return error(CODE_INVALID_TYPE, "Unsupported display driver type: %d", config->driver_type);
    }

    return CODE_SUCCESS;
}

code_t display_mgr_get_display(display_mgr_t *self, sindex_t index, managed_display_t **out_display) {
    if (abs(index) > self->displays.count - 1) {
        return error(CODE_OUT_OF_BOUNDS, "Display index %d out of bounds (count=%d)", index, self->displays.count);
    }
    if (index < 0) {
        index = self->displays.count + index;
    }

    *out_display = arraylist_get(&self->displays, index);

    if (*out_display == NULL) {
        return error(CODE_NULL_REF, "Display not found at index %d", index);
    }

    return CODE_SUCCESS;
}

sindex_t display_mgr_get_display_index(display_mgr_t *self, display_t *display) {
    if (self == NULL || display == NULL) {
        return INDEX_INVALID;
    }

    for (sindex_t i = 0; i < self->displays.count; i++) {
        managed_display_t *md = arraylist_get(&self->displays, i);
        if (md->display == display) {
            return i;
        }
    }

    return INDEX_NOT_FOUND;
}

managed_display_t *display_mgr_get_default(display_mgr_t *self) {
    if (self == NULL) {
        error(CODE_NULL_REF, "Display manager is NULL");
        return NULL;
    }

    if (self->default_display != NULL) {
        return self->default_display;
    } else if (self->displays.count > 0) {
        managed_display_t *md = arraylist_get(&self->displays, 0);
        if (md == NULL) {
            error(CODE_NULL_REF, "Managed display 0 is a NULL");
            return NULL;
        }
        return md;
    } else {
        error(CODE_NULL_REF, "No displays available");
        return NULL;
    }
}

code_t display_mgr_set_default(display_mgr_t *self, display_t *display) {
    validatec(self != NULL && display != NULL, CODE_NULL_REF);
    
    sindex_t ix = display_mgr_get_display_index(self, display);
    if (ix == INDEX_INVALID) {
        return error(CODE_INVALID_PARAM, "Display not found");
    }
    self->default_display = arraylist_get(&self->displays, ix);
    validatec(self->default_display != NULL, CODE_NULL_REF);
    return CODE_SUCCESS;
}




drawing_surface_t *managed_display_get_surface(managed_display_t *md) {
    if (md == NULL) {
        error(CODE_NULL_REF, "Managed display is NULL");
        return NULL;
    }

    if (md->frame_buf != NULL) {
        return &md->frame_buf->surface;
    } else {
        return display_get_surface(md->display);
    }
}

#endif