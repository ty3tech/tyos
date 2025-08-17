// #include "t3/rp2/pio.h"
// #include "t3/io/pins.h"
// #include "t3/ic/io/snx4595.h"


// #if HAL_CAPS(PIO)
// #if OS_CAPS(IC_SNx4595)

// /**** PIO FUNCTIONS */
// // https://github.com/Gerhard-Vienna/PICO-PIO-74HC595/blob/main/CMakeLists.txt


// #include "snx4595.pio.h"


// typedef struct {
//     PIO pio;
//     inst_num_t sm_inst;
//     uint32_t pin_base;
// } snx4595_pio_config_t;


// snx4595_config_t snx4595_get_pio_defaults(pin_number_t pin_base) {
//     return (snx4595_config_t) {
//         .pio = {
//             .pio = pio0,
//             .sm_inst = 1,
//             .pin_base = pin_base
//         }
//     };
// }

// static code_t __snx4595_init_pio(snx4595_t *self) {
//     // call into compiled pio code
//     snx4595_pio_init(self->config.pio.pio, self->config.pio.sm_inst, self->config.pio.pin_base);

//     return CODE_SUCCESS;
// }

// code_t snx4595_init(snx4595_t *self, snx4595_interface_mode_t mode, snx4_chain_len_t chain_len, snx4595_config_t *config) {
//     if (mode == SNx4595_MODE_PIO) {
//         if (config.pio.pio == NULL) {
//             return error(CODE_INVALID_ARGS, "PIO config is required for SNx4595_MODE_PIO");
//         }
//         __snx4595_init_pio(self);
//         return error(CODE_UNSUPPORTED, "SNx4595_MODE_PIO not supported");


//     return CODE_SUCCESS;
// }

// void snx4595_write_byte(snx4595_t *self, byte_t data) {
//     self->data[0] = data;
//     __snx4595_begin_op(self);

//     if (self->mode == SNx4595_MODE_PIO) {
//         snx4595_pio_write(self->config.pio.pio, self->config.pio.sm_inst, (uint32_t)data);
//     }
//     __snx4595_end_op(self);
// }

// void snx4595_write(snx4595_t *self, void *data, snx4_chain_len_t len) {
//     if (len > self->chain_len) {
//         raise_error_msgf("data len %i larger than chain_len %i", len, self->chain_len);
//     }

//     int8_t i;
//     for (i = 0; i < len; i++) {
//         self->data[i] = ((byte_t *)data)[i];
//     }
//     // self->data = data;
//     __snx4595_begin_op(self);

//     if (self->mode == SNx4595_MODE_PIO) {
//         if (len > 4) {
//             raise_error_msg("PIO only supports a chain length up to 4 devices.");
//         }

//         uint32_t pdata;
//         for (i = 0; i < len; i++) {
//             // should this be MSB or LSB?
//             pdata |= (self->data[i] << (i * 8));
//         }
//         snx4595_pio_write(self->config.pio.pio, self->config.pio.sm_inst, pdata);
//     }

//     __snx4595_end_op(self);
// }

// #endif
// #endif
