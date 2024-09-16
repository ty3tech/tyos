#include "t3/io/pins.h"

void test_595(snx4595_t *shift_reg) {
    uint8_t data = 0;
    printf("testing snx4595 in mode %s\n", snx4595_get_mode_name(shift_reg));

    while (data < 255) {
        printf("writing %i...\n", data);
        snx4595_write_byte_blocking(shift_reg, data);
        printf("data set to %i\n", data);
        data++;
        // if (data == 255) {
        //     data = 255;
        // } else {
        //     data = 0;
        // }
        sleep_ms(250);
    }
}

int main() {
    // snx4595_t *shift_reg = snx4595_create_spi_default(1);
    // snx4595_t *shift_reg = snx4595_create_spi(spi_create_inst(2, 3, IO_PIN_NULL, 5), 1000000, 1);
    snx4595_t *shift_reg = snx4595_create(3, 2, 5, IO_PIN_NULL, IO_PIN_NULL, 1);
    // snx4595_t *shift_reg = snx4595_create_pio_default(4, 1);

    test595(shift_reg);

    return 0;
}