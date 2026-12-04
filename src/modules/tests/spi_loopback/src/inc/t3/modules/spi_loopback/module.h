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


code_t spi_loopback_init();
code_t spi_loopback_get_streams(stream_t **send, stream_t **recv);
code_t spi_loopback_start();
code_t spi_loopback_enable(bool enabled);
code_t spi_loopback_update();
code_t spi_loopback_stop();
code_t spi_loopback_dispose();
