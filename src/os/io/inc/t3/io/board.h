#pragma once

#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/io/cpu.h"
#include "t3/io/irq.h"
// #include "t3/io/uart.h"
#include "t3/hal/board.h"
#include "t3/hal/claims.h"


#if OS_CAPS(IO_BOARD)

typedef struct {
    hw_device_type_t type;
    ptr_t min_addr;
    ptr_t max_addr;
    inst_num_t min_count;
    inst_num_t max_count;
    impl_t impl;
} hw_device_criteria_t;
#define HW_DEVICE_CRITERIA_DEFAULTS \
    .type = HW_DEVICE_TYPE_UNKNOWN, \
    .min_addr = 0, \
    .max_addr = 0, \
    .min_count = 0, \
    .max_count = 0, \
    .impl = 0
#define HW_DEVICE_CRITERIA(...) CONFIG(hw_device_criteria_t, HW_DEVICE_CRITERIA_DEFAULTS OPT_VARGS(__VA_ARGS__))

code_t hw_claims_request_any(hw_claims_t *self, inst_num_t *claim_out);
code_t hw_claims_request(hw_claims_t *self, inst_num_t inst_num);
code_t hw_claims_release(hw_claims_t *claims, inst_num_t inst_num);
len_t hw_claims_available_count(hw_claims_t *claims);
len_t hw_claims_consumed_count(hw_claims_t *claims);
void hw_claims_print(hw_claims_t *claims, bool claimed, bool available);

board_t *board_create_local();
board_t *board_get_local();
board_t *board_create();
code_t board_init(board_t *board, bool init_gpio);
code_t board_get_hw_device_at(board_t *self, ptr_t addr, hw_device_t **out_device);
code_t board_get_hw_devices(board_t *self, hw_device_criteria_t *crit, hw_device_t **out_devices, inst_num_t *out_count);

#if OS_CAPS(IO_CPU)
cpu_t *board_get_available_cpu(board_t *self);
cpu_t *board_get_cpu(board_t *self, cpu_id_t cpu_id);
cpu_core_t *board_get_cpu_core(board_t *self, cpu_id_t cpu_id, inst_num_t core_num);
cpu_core_t *board_get_current_cpu_core(board_t *self);
cpu_core_t *board_get_available_cpu_core(board_t *self);
#endif
#if OS_CAPS(IO_PWM_OUT)
code_t board_claim_available_pwmout(board_t *self, pwmout_t **out_pwmout);
code_t board_claim_pwmout(board_t *self, inst_num_t inst_num, pwmout_t **out_pwmout);
code_t board_get_available_pwmout(board_t *self, pwmout_t **out_pwmout);
code_t board_get_pwmout(board_t *self, inst_num_t inst_num, pwmout_t **out_pwmout);
#endif
#if OS_CAPS(IO_UART)
uart_t *board_get_uart(board_t *self, inst_num_t inst_num);
#endif
#if OS_CAPS(IO_SPI)
spi_bus_t *board_get_spi(board_t *self, inst_num_t inst_num);
#endif
#if OS_CAPS(IO_I2C)
i2c_bus_t *board_get_i2c(board_t *self, inst_num_t inst);
#endif
#if OS_CAPS(IO_ADC)
input_adc_t *board_get_adc(board_t *self, inst_num_t inst_num);
input_adc_t *board_claim_adc(board_t *self, inst_num_t inst_num);
#endif
#if OS_CAPS(IO_GPIO)
io_pin_t *board_get_pin(board_t *self, inst_num_t pin_num, pin_num_scheme_t scheme);
io_pin_t * board_claim_pin(board_t *self, inst_num_t pin_num, pin_num_scheme_t scheme);
bool board_try_claim_pin(board_t *self, inst_num_t pin_num, pin_num_scheme_t scheme, io_pin_t *out_pin);
bool board_can_claim_pin(board_t *self, inst_num_t pin_num, pin_num_scheme_t scheme);
bool board_release_pin(board_t *self, inst_num_t pin_num, pin_num_scheme_t scheme);
#endif
#if OS_CAPS(IO_DMA)
dma_channel_t *board_get_dma_ch(board_t *self, inst_num_t inst_num);
code_t board_claim_dma_ch(board_t *self, inst_num_t inst_num, dma_channel_t **dma_out);
code_t board_claim_available_dma_ch(board_t *board, dma_channel_t **dma_out);
code_t board_release_dma_ch(board_t *self, inst_num_t inst_num);
#endif
#if OS_CAPS(IO_IRQ)
bool board_irq_inst_num_is_valid(board_t *self, inst_num_t inst_num);
irq_t *board_get_irq(board_t *self, inst_num_t inst_num);
irq_t *board_get_irq_type(board_t *self, irq_type_t type, inst_num_t sub_inst_num);
irq_mask_tr board_get_irq_user_mask(board_t *self);
irq_mask_tr board_get_irq_hardware_mask(board_t *self);
#if OS_CAPS(IO_GPIO)
irq_t *board_get_gpio_irq(board_t *self, pin_number_t pin_num);
#endif
#if OS_CAPS(IO_STORAGE)
storage_device_t *board_get_storage_device(board_t *self, id64_t dev_id);
#endif
#endif

// io_pin_t *board_init_io_pin(board_t *self, io_pin_t *pin, pin_number_t pin_num, bool active_high);
// void board_print_size();

#endif