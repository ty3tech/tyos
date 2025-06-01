#include "t3/ic/io/mcp23x17.h"


// I2C control byte
// S 0 1 0 0 A2 A1 A0 R/W ACK

// SPI control byte
// 0 1 0 0 A2 A1 A0 R/W
static code_t __write_control_byte(mcp23x17_t *self, bool rw) {
    byte_t ctrlb = rw | (self->hw_addr << 1) | (0b0100 << 4) | rw;

}


code_t mcp23x17_write_register(mcp23x17_t *self, mcp23x17_reg_t reg, mcp23x17_bank_t bank, byte_t reg_data) {
    byte_t op_code = bank + reg;
    
}
