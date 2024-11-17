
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
#if OS_CAPS(CORE_RAND)


#define E 10


WEAK uint64_t hal_rand64() {
    return hal_rand32() | ((uint64_t)hal_rand32() << 32);
}

WEAK code_t hal_rand_bytes(void *buf, len_t size) {
    validatec(buf != NULL, CODE_NULL_REF);

    // TODO: test this if hal doesn't provide it
    uint32_t r;
    uint8_t ib = 0;
    for (size_t i = 0; i < size; i++) {
        r = hal_rand32();
        for (ib = 0; ib < 4; ib++) {
            ((uint8_t *)buf)[i++] = ((uint8_t *)&r)[ib];
            if (i >= size) {
                break;
            }
        }
    }

    return CODE_SUCCESS;
}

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

char rand_char(char min_inc, char max_inc) {
    return (char)rand_int32(min_inc, max_inc);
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



// ALLOCS
bytes_t *rand_bytes(len_t min, len_t max) {
    bytes_t *bytes = bytes_alloc(rand_range(min, max));

    if (bytes == NULL) {
        error(CODE_ALLOC_FAIL, "rand_bytes: failed to allocate bytes");
        return NULL;
    }

    if_try(hal_rand_bytes(bytes->buf, bytes->size)) {
        return bytes;
    } else {
        mem->try_free(bytes);
        return NULL;
    }
}

// ALLOCS
blob_t *rand_blob(len_t min, len_t max, char min_char, char max_char) {
    blob_t *blob = blob_alloc(rand_range(min, max));
    
    if (blob == NULL) {
        error(CODE_ALLOC_FAIL, "rand_blob: failed to allocate blob");
        return NULL;
    }

    for (len_t i = 0; i < blob->size; i++) {
        blob->buf[i] = rand_char(min_char, max_char);
    }
    return blob;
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
