
#include "t3/hal/rand.h"
#include "t3/rand.h"



// TODO: use 128bit calls and cache buffer of unused?
// static uint8_t __rpnt = 2;
// static uint64_t __rbuff;

// static void __refill_buff() {
//     __rbuff = hal_rand64();
//     __rpnt = 0;
// }

#if HAL_CAPS(RAND)
#if SYS_CAPS(CORE_RAND)


#define E 10

uint16_t rand8() {
    return rand32() & 0xff;
}

uint16_t rand16() {
    return rand32() & 0xffff;
}

uint32_t rand32() {
    // TODO: non-hw random number generator?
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

unsigned long rand64() {
    return hal_rand64();
}

float randf() {
    return (float)rand32() / (float)UINT32_MAX;
}

double randd() {
    return (double)rand64() / (double)UINT64_MAX;
}

int rand_int32(int32_t min_inc, int32_t max_inc) {
    int32_t n = (int32_t)(roundf((float)(max_inc - min_inc) * randf()));
    // uint32_t n = float2ufix(roundf(ufix2float(max_inc - min_inc, E) * randf()), E);
    return min_inc + n;
}

unsigned int rand_uint32(uint32_t min_inc, uint32_t max_inc) {
    uint32_t n = (uint32_t)(roundf((float)(max_inc - min_inc) * randf()));
    // uint32_t n = float2ufix(roundf(ufix2float(max_inc - min_inc, E) * randf()), E);
    return min_inc + n;
}

long rand_int64(int64_t min_inc, int64_t max_inc) {
    int64_t n = (int64_t)(round((double)(max_inc - min_inc) * randd()));
    return min_inc + n;
}

unsigned long rand_uint64(uint64_t min_inc, uint64_t max_inc) {
    uint64_t n = (uint64_t)(round((double)(max_inc - min_inc) * randd()));
    return min_inc + n;
}

byte_t rand_byte(byte_t min_inc, byte_t max_inc) {
    return (byte_t)rand_int32(min_inc, max_inc);
}

unsigned int rand_range(unsigned int min_inc, unsigned int max_exc) {
    return rand_uint32(min_inc, max_exc - 1);
}

unsigned int rand_flag(unsigned int min, unsigned int max) {
    return 1 << rand_uint32(min, max);
}

bytes_t rand_bytes(size_t min, size_t max) {
    bytes_t bytes = {0};
    size_t len = rand_range(min, max);
    bytes.buf = (byte_t*)talloc(len);
    bytes.size = len;

    for (size_t i = 0; i < len; i++) {
        bytes.buf[i] = rand_byte(0, UINT8_MAX);
    }

    return bytes;
}

time_base_t rand_time(time_base_t min_inc, time_base_t max_inc) {
    if (sizeof(time_base_t) <= sizeof(int)) {
        return (time_base_t)rand_int32((int)min_inc, (int)max_inc);
    } else if (sizeof(time_base_t) == sizeof(uint64_t)) {
        return (time_base_t)rand_int64((long)min_inc, (long)max_inc);
    } else {
        raise_error_msgf("time_base_t is of an unsupported size: %i", sizeof(time_base_t));
        return 0;
    }
}

bool rand_chance(float chance) {
    return randf() <= chance;
}

#endif
#endif
