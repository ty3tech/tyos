#include "t3/pico/core.h"


void hal_time_init() {
    // TODO: any clock setup?
}

ticks_t hal_get_ticks() {
    return time_us_64();
}

void hal_sleep(uint64_t ticks) {
    sleep_us(ticks);
}