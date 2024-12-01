#include "t3/esp32/core.h"
#include "t3/hal/rand.h"
#include "t3/core/bin.h"
#include "esp_random.h"


uint64_t hal_rand64() {
    uint64_t r;
    esp_fill_random(&r, sizeof(r));
    return r;
}

uint32_t hal_rand32() {
    return esp_random();
}

code_t hal_rand_bytes(void *buf, len_t size) {
    esp_fill_random(buf, size);
    return CODE_SUCCESS;
}
