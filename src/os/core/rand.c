
#include "t3/hal/rand.h"
#include "t3/rand.h"
#include "t3/math.h"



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

uint8_t randu8() {
    return randu32() & 0xff;
}

int8_t rand8() {
    return rand32() & 0xff;
}

uint16_t randu16() {
    return randu32() & 0xffff;
}

int16_t rand16() {
    return rand32() & 0xffff;
}

uint32_t randu32() {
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

int32_t rand32() {
    // TODO: non-hw random number generator?
    return (int32_t)hal_rand32();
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

uint64_t randu64() {
    return hal_rand64();
}

int64_t rand64() {
    return (int64_t)hal_rand64();
}

float randf() {
    return (float)randu32() / (float)UINT32_MAX;
}

double randd() {
    return (double)randu64() / (double)UINT64_MAX;
}

int8_t rand_range8(int8_t min_inc, int8_t max_inc) {
    validates(max_inc >= min_inc, "rand_range8: max_inc must be greater than or equal to min_inc");

    int8_t n = (int8_t)(roundf((float)(max_inc - min_inc) * randf()));
    return min_inc + n;
}

uint8_t rand_rangeu8(uint8_t min_inc, uint8_t max_inc) {
    validates(max_inc >= min_inc, "rand_rangeu8: max_inc must be greater than or equal to min_inc");

    uint8_t n = (uint8_t)(roundf((float)(max_inc - min_inc) * randf()));
    return min_inc + n;
}

uint16_t rand_rangeu16(uint16_t min_inc, uint16_t max_inc) {
    validates(max_inc >= min_inc, "rand_rangeu16: max_inc must be greater than or equal to min_inc");

    uint16_t n = (uint16_t)(roundf((float)(max_inc - min_inc) * randf()));
    // uint32_t n = float2ufix(roundf(ufix2float(max_inc - min_inc, E) * randf()), E);
    return min_inc + n;
}

int16_t rand_range16(int16_t min_inc, int16_t max_inc) {
    validates(max_inc >= min_inc, "rand_range16: max_inc must be greater than or equal to min_inc");

    int16_t n = (int16_t)(roundf((float)(max_inc - min_inc) * randf()));
    // uint32_t n = float2ufix(roundf(ufix2float(max_inc - min_inc, E) * randf()), E);
    return min_inc + n;
}

int32_t rand_range32(int32_t min_inc, int32_t max_inc) {
    validates(max_inc >= min_inc, "rand_range32: max_inc must be greater than or equal to min_inc");

    int32_t n = (int32_t)(roundf((float)(max_inc - min_inc) * randf()));
    // uint32_t n = float2ufix(roundf(ufix2float(max_inc - min_inc, E) * randf()), E);
    return min_inc + n;
}

uint32_t rand_rangeu32(uint32_t min_inc, uint32_t max_inc) {
    validates(max_inc >= min_inc, "rand_rangeu32: max_inc must be greater than or equal to min_inc");

    uint32_t n = (uint32_t)(roundf((float)(max_inc - min_inc) * randf()));
    // uint32_t n = float2ufix(roundf(ufix2float(max_inc - min_inc, E) * randf()), E);
    return min_inc + n;
}

int64_t rand_range64(int64_t min_inc, int64_t max_inc) {
    validates(max_inc >= min_inc, "rand_range64: max_inc must be greater than or equal to min_inc");

    int64_t n = (int64_t)(round((double)(max_inc - min_inc) * randd()));
    return min_inc + n;
}

uint64_t rand_rangeu64(uint64_t min_inc, uint64_t max_inc) {
    validates(max_inc >= min_inc, "rand_rangeu64: max_inc must be greater than or equal to min_inc");

    uint64_t n = (uint64_t)(round((double)(max_inc - min_inc) * randd()));
    return min_inc + n;
}

float rand_rangef(float min_inc, float max_inc) {
    validates(max_inc >= min_inc, "rand_rangef: max_inc must be greater than or equal to min_inc");

    float n = (float)((max_inc - min_inc) * randf());
    return min_inc + n;
}

bool rand_bool() {
    return (byte_t)rand_range8(0, 1) > 0;
}

char rand_char(char min_inc, char max_inc) {
    return (char)rand_range32(min_inc, max_inc);
}

byte_t rand_byte(byte_t min_inc, byte_t max_inc) {
    return (byte_t)rand_range32(min_inc, max_inc);
}

len_t rand_len(len_t min_inc, len_t max_exc) {
    return rand_rangeu32(min_inc, max_exc - 1);
}

uint32_t rand_flag(uint32_t min, uint32_t max) {
    return 1 << rand_rangeu32(min, max);
}



// ALLOCS
bytes_t *rand_bytes(len_t min, len_t max) {
    bytes_t *bytes = bytes_alloc(rand_rangeu32(min, max));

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

code_t rand_fill(void *buf, len_t size) {
    validates(buf != NULL, "rand_fill: buffer must not be NULL");

    if_try(hal_rand_bytes(buf, size)) {
        return CODE_SUCCESS;
    } else {
        return error(_os_code, "rand_fill: failed to fill buffer with random bytes");
    }
}

code_t rand_fill_ascii(void *buf, len_t size, bool terminate) {
    validates(buf != NULL, "rand_fill: buffer must not be NULL");

    for (int i = 0; i < (size - terminate); i++) {
        // fill buffer with random ASCII characters
        // https://en.wikipedia.org/wiki/ASCII
        char c = rand_rangeu8(32, 126);
        ((char *)buf)[i] = c;
    }
    if (terminate) {
        ((char *)buf)[size - 1] = '\0';
    }

    return CODE_SUCCESS;
}

// ALLOCS
blob_t *rand_blob(len_t min, len_t max, char min_char, char max_char, bool terminate) {
    blob_t *blob = blob_alloc(rand_rangeu32(min, max));
    
    if (blob == NULL) {
        error(CODE_ALLOC_FAIL, "rand_blob: failed to allocate blob");
        return NULL;
    }

    for (len_t i = 0; i < (blob->size - terminate); i++) {
        blob->buf[i] = rand_char(min_char, max_char);
    }
    if (terminate) {
        blob->buf[blob->size - 1] = '\0';
    }
    return blob;
}

time_base_t rand_time(time_base_t min_inc, time_base_t max_inc) {
    if (sizeof(time_base_t) <= sizeof(int)) {
        return (time_base_t)rand_range32((int)min_inc, (int)max_inc);
    } else if (sizeof(time_base_t) == sizeof(uint64_t)) {
        return (time_base_t)rand_range64((long)min_inc, (long)max_inc);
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
