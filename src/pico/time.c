#include "t3/pico/core.h"



ticks_t hal_get_ticks() {
    return time_us_64();
}

void hal_sleep(uint64_t ticks) {
    sleep_us(ticks);
}