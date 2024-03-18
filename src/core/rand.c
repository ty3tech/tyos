#include "t3/rand.h"
#include "pico/rand.h"

// TODO: use 128bit calls and cache buffer of unused?
static uint8_t __rpnt = 0;
static rng_128_t __rbuff;

static void __refill_buff() {
    get_rand_128(&__rbuff);
}

uint32_t rand32() {
    if (__rpnt >= 3) {
        __refill_buff();
        __rpnt = 0;
    }

    return (uint32_t)(__rbuff.r[__rpnt % 2] >> (__rpnt++ % 2));
}

uint64_t rand64() {
    return (uint64_t)(rand32() | rand32());
}

float randf() {
    return (float)rand32() / UINT32_MAX;
}

int32_t rand_int(int32_t min_inc, uint32_t max_inc) {
    return min_inc + ((max_inc - (min_inc - 1)) * randf());
}

uint8_t rand_byte(uint8_t min_inc, uint8_t max_inc) {
    return min_inc + ((max_inc - (min_inc - 1)) * randf());
}

int32_t rand_range(int32_t min_inc, uint32_t max_exc) {
    return min_inc + ((max_exc - min_inc) * randf());
}

bool rand_chance(float chance) {
    return randf() <= chance;
}