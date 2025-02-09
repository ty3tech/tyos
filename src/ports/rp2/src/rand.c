#include "t3/rp2/core.h"
#include "t3/hal/rand.h"

#if HAL_CAPS(RAND)

#include "pico/rand.h"

uint32_t hal_rand32() {
    return get_rand_32();
}

uint64_t hal_rand64() {
    return get_rand_64();
}

#endif