#pragma once

#include "t3/core.h"
#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/messages.h"
#include "t3/sys/proc.h"


#define SPI_MASTER_CS_PIN 17
#define SPI_SLAVE_CS_PIN 9


typedef struct {
    module_t base;
} spi_loopback_module_t;


extern spi_loopback_module_t spi_loopback_mod;


code_t spi_loopback_init(module_t *self, module_reg_t *reg);
code_t spi_loopback_get_streams(module_t *self, stream_t **send, stream_t **recv);
code_t spi_loopback_start(module_t *self);
code_t spi_loopback_enable(module_t *self, bool enabled);
code_t spi_loopback_update(module_t *self);
code_t spi_loopback_stop(module_t *self);
code_t spi_loopback_dispose(module_t *self);
