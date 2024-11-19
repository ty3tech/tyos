#include "t3/coroutines.h"


cr_t *cr_create() {
    cr_t *cr = mem->alloc(sizeof(cr_t)); 
    cr_init(cr);
    return cr;
}

void cr_init(cr_t *cr) {
    cr->state = 0; 
    cr->result = CODE_IN_PROGRESS;
    hashtable_init(&cr->context, &HASHTABLE_CREATE_ARGS(.key_type = HASHTABLE_KEY_STR, .key_size = sizeof(char *))); 
}

bool cr_is_finished(cr_t *cr) {
    return cr->result != CODE_IN_PROGRESS;
}

void cr_dispose(cr_t *cr) {
    hashtable_clear(&cr->context, true, false); 
    cr->state = -1;
    cr->result = CODE_DISPOSED;
}