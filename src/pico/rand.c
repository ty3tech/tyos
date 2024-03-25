#include "t3/pico/core.h"
#include "pico/rand.h"
#include "t3/hal/rand.h"

uint32_t hal_rand32() {
    return get_rand_32();
}

uint64_t hal_rand64() {
    return get_rand_64();
}