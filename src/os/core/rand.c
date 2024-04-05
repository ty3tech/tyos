#ifdef T3_MOD_CORE_RAND

#include "t3/hal/rand.h"
#include "t3/rand.h"
#include "t3/log.h"


#ifdef HAL_CAPS_RAND

#define E 10
// TODO: use 128bit calls and cache buffer of unused?
static uint8_t __rpnt = 2;
static uint64_t __rbuff;

static void __refill_buff() {
    __rbuff = hal_rand64();
    __rpnt = 0;
}

uint32_t rand32() {
    return hal_rand32();
    // __rpnt++;

    // if (__rpnt >= 2) {
    //     __refill_buff();
    // }

    // if (__rpnt > 0) {
    //     return (uint32_t)(__rbuff >> 32);
    // } else {
    //     return (uint32_t)__rbuff;
    // }
}

uint64_t rand64() {
    return hal_rand64();
}

float randf() {
    return (float)rand32() / (float)UINT32_MAX;
}

int32_t rand_int(int32_t min_inc, uint32_t max_inc) {
    uint32_t n = (uint32_t)(roundf((float)(max_inc - min_inc) * randf()));
    // uint32_t n = float2ufix(roundf(ufix2float(max_inc - min_inc, E) * randf()), E);
    return min_inc + n;
}

uint8_t rand_byte(uint8_t min_inc, uint8_t max_inc) {
    return (uint8_t)rand_int(min_inc, max_inc);
}

int32_t rand_range(int32_t min_inc, uint32_t max_exc) {
    return rand_int(min_inc, max_exc - 1);
}

uint8_t rand_flag(uint8_t min, uint8_t max) {
    return 1 << rand_byte(min, max);
}

bool rand_chance(float chance) {
    return randf() <= chance;
}

#endif

#endif