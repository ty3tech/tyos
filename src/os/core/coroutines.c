#include "t3/coroutines.h"


// WARNING: allocs
void cr_reset(cr_t *cr) {
    cr->state = CR_STATE_INIT;
    cr->result = CODE_IN_PROGRESS;
    cr->fn = NULL;
    if (cr->context.length > 0) {
        error(CODE_INVALID_STATE, "cr_reset: context is not empty, coroutine is out of sync");
        hashtable_clear(&cr->context, true);
    }
}

cr_t *cr_create() {
    cr_t *cr = MALLOC(sizeof(cr_t)); 
    cr_init(cr);
    cr->allocd = true;
    return cr;
}

void cr_init(cr_t *cr) {
    cr->allocd = false;
    hashtable_init(&cr->context, &HASHTABLE_CONFIG(.key_type = HASHTABLE_KEY_STR, .key_size = sizeof(char *))); 
    cr_reset(cr);
}

// TODO: what's the expectation here if cr == NULL? 
// if it's NULL it could be considered finished and disposed and NULL'd out...
// or it could be considered !finished because it's not running and/or hasn't run yet...
// ideally the caller would check for NULL before calling this function and handle that scenario accordingly
bool cr_is_finished(cr_t *cr) {
    if (cr == NULL) {
        return false;
    }
    return cr->result != CODE_IN_PROGRESS;
}


ptr_t cr_context_alloc(cr_t *cr, ptr_t key, size_t data_size) {
    if (cr == NULL) {
        return NULL;
    }

    if (hashtable_contains_key(&cr->context, key)) {
        return hashtable_get(&cr->context, key);
    } else {
        ptr_t data = MALLOC0(data_size);
        if (data == NULL) {
            return NULL;
        }
        if_try(hashtable_insert(&cr->context, key, data)) {
            return data;
        } else {
            FREE(data);
            error(CODE_ALLOC_FAIL, "cr_context_alloc: failed to insert key %s into context", (char *)key);
            return NULL;
        }
    }
}

uint32_t *cr_context_uint32(cr_t *cr, void *key, uint32_t init_value) {
    uint32_t *value = cr_context_alloc(cr, key, sizeof(uint32_t));

    if (value != NULL) {
        *value = init_value;
    }
    return value;
}

uint8_t *cr_context_uint8(cr_t *cr, void *key, uint8_t init_value) {
    uint8_t *value = cr_context_alloc(cr, key, sizeof(uint8_t));

    if (value != NULL) {
        *value = init_value;
    }
    return value;
}

void cr_dispose(cr_t *cr) {
    if (cr != NULL) {
        if (cr->state == CR_STATE_DISPOSED) {
            warn("cr_dispose: coroutine already disposed");
            return;
        }
        hashtable_dispose(&cr->context, true);
        cr->state = CR_STATE_DISPOSED;
        cr->result = CODE_DISPOSED;

        if (cr->allocd) {
            FREE(cr);
        }
    }
}