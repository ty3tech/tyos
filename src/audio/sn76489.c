// https://github.com/maxint-rd/mxUnifiedSN76489/tree/master
// https://github.com/allenhuffman/MusicSequencerTest/tree/master

#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "t3/sn76489.h"
#include "t3/io.h"


sn76589_t sn76589_create(uint clock, uint ce, uint we) {
    sn76589_t self = { .clock = clock, .ce = ce };

    gpio_set_function(clock, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(clock);
    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv(&config, 80.f);
    pwm_set_wrap(slice_num, 0xffff);
    pwm_set_chan_level(slice_num, PWM_CHAN_A, 0xffff / 2);

    gpio_init(ce);
    gpio_set_dir(ce, GPIO_OUT);
    gpio_pull_up(ce);

    return self;
}