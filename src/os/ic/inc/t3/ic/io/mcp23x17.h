#pragma once


#include "t3/core.h"
#include "t3/io/pins.h"



// TABLE 3-1:    REGISTER ADDRESSES
// Address       Address        
// IOCON.BANK=1  IOCON.BANK=0   Access to:
// ----------------------------------------
// 00h           00h            IODIRA
// 10h           01h            IODIRB
// 01h           02h            IPOLA
// 11h           03h            IPOLB
// 02h           04h            GPINTENA
// 12h           05h            GPINTENB
// 03h           06h            DEFVALA
// 13h           07h            DEFVALB
// 04h           08h            INTCONA
// 14h           09h            INTCONB
// 05h           0Ah            IOCON
// 15h           0Bh            IOCON
// 06h           0Ch            GPPUA
// 16h           0Dh            GPPUB
// 07h           0Eh            INTFA
// 17h           0Fh            INTFB
// 08h           10h            INTCAPA
// 18h           11h            INTCAPB
// 09h           12h            GPIOA
// 19h           13h            GPIOB
// 0Ah           14h            OLATA
// 1Ah           15h            OLATB



typedef enum {
    MCP23x17_REG_IODIR = 0x00,
    MCP23x17_REG_IPOL = 0x01,
    MCP23x17_REG_GPINTEN = 0x02,
    MCP23x17_REG_DEFVAL = 0x03,
    MCP23x17_REG_INTCON = 0x04,
    MCP23x17_REG_IOCON = 0x05,
    MCP23x17_REG_GPPU = 0x06,
    MCP23x17_REG_INTF = 0x07,
    MCP23x17_REG_INTCAP = 0x08,
    MCP23x17_REG_GPIO = 0x09,
    MCP23x17_REG_OLAT = 0x0A,
} mcp23x17_reg_t;

typedef enum {
    MCP23x17_BANK_A = 0x00,
    MCP23x17_BANK_B = 0x10,
} mcp23x17_bank_t;

typedef enum {
    MCP23x17_INTERFACE_MODE_UNKNOWN,
    MCP23x17_INTERFACE_MODE_GPIO,
    MCP23x17_INTERFACE_MODE_I2C,
    MCP23x17_INTERFACE_MODE_SPI,
    MCP23x17_INTERFACE_MODE_SERIAL,
    MCP23x17_INTERFACE_MODE_CUSTOM,
} mcp23x17_interface_mode_t;


typedef struct {
    mcp23x17_interface_mode_t mode;
} mcp23x17_interfaces_t;

typedef struct {
    byte_t hw_addr;
} mcp23x17_t;


typedef struct {
    slen_t chain_len;
} mcp23x17_config_t;


code_t mcp23x17_init();

code_t mcp23x17_write_register(mcp23x17_t *self, mcp23x17_reg_t reg, mcp23x17_bank_t bank, byte_t reg_data);