#include "t3/esp32/core.h"
#include "t3/hal/atomic.h"
#include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
#include "freertos/semphr.h"


code_t hal_atomic_op_init(atomic_op_t *op) {
    SemaphoreHandle_t mutex = xSemaphoreCreateMutex();
    op->impl = mutex;
    return CODE_SUCCESS;
}

code_t hal_atomic_op_begin(atomic_op_t *op) {
    SemaphoreHandle_t mutex = op->impl;

    bool taken = xSemaphoreTake(mutex, op->wait_timeout);

    if (!taken) {
        return error(CODE_TIMEOUT, "atomic_op %i: failed to take mutex", op->id);
    } else {
        return CODE_SUCCESS;
    }
}

code_t hal_atomic_op_end(atomic_op_t *op) {
    SemaphoreHandle_t mutex = op->impl;

    bool given = xSemaphoreGive(mutex);

    if (!given) {
        return error(CODE_INVALID_STATE, "atomic_op %i: failed to give mutex", op->id);
    } else {
        return CODE_SUCCESS;
    }
}

void hal_atomic_op_dispose(atomic_op_t *op) {
    SemaphoreHandle_t mutex = op->impl;
    vSemaphoreDelete(mutex);
}

id32_t hal_atomic_op_assign_id(atomic_op_t *op) {
    if (op->impl == NULL) {
        return 0;
    }
    return (id32_t)op->impl;
}