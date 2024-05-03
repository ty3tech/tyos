#include "t3/serialization.h"
#include "t3/lib/binn/binn.h"
#include "t3/log.h"


#define BINN_HEADER_SIZE 9
#define SERIALIZER_DEF_BUF_SIZE 256


static bool __validate(serializer_t *self, BOOL result) {
    if (!result) {
        error(CODE_ERROR, "serializer error: state=%i, pos=%i, buf=%s", self->state, self->pos, self->data->buf);
        self->state = SERIALIZER_STATE_ERROR;
        return false;
    } else {
        return true;
    }
}

void serializer_init(serializer_t *self, bytes_t *data) {
    self->pos = 0;
    
    if (data == NULL) {
        self->data = bytes_alloc(SERIALIZER_DEF_BUF_SIZE);
    } else {
        self->data = data;
    }

    bytes_init(&self->obj, NULL, 0);
    binn_load_ex(data->buf, data->size, &self->binn);
}

code_t serializer_begin_write(serializer_t *self, unsigned int size) {
    // __validate(self, binn_create(&self->binn, BINN_OBJECT, size + BINN_HEADER_SIZE, self->data->buf));
    if (__validate(self, binn_create(&self->binn, BINN_OBJECT, size + BINN_HEADER_SIZE, NULL))) {
        self->state = SERIALIZER_STATE_BEGIN_WRITE;
        self->pos = 0;
    }
}

bytes_t *serializer_end_write(serializer_t *self) {
    self->state = SERIALIZER_STATE_IDLE;
    bytes_init(&self->obj, binn_ptr(&self->binn), binn_size(&self->binn));
    return &self->obj;
}

code_t serializer_begin_read(serializer_t *self, bytes_t *data) {
    if (__validate(self, binn_load_ex(data->buf, data->size, &self->binn))) {
        self->state = SERIALIZER_STATE_BEGIN_READ;
        bytes_init(&self->obj, binn_ptr(&self->binn), binn_size(&self->binn));
        self->pos = 0;
        return CODE_SUCCESS;
    }
}

code_t serializer_write(serializer_t *self, const char *field_name, int data_type, void *pvalue, unsigned int size) {
    self->state = SERIALIZER_STATE_WRITE;
    if (__validate(self, binn_object_set(&self->binn, field_name, data_type, pvalue, size))) {
        self->pos += size;
        return CODE_SUCCESS;
    }
}

code_t serializer_read(serializer_t *self, const char *key, int type, void *pvalue) {
    self->state = SERIALIZER_STATE_READ;
    int read = 0;
    if (__validate(self, binn_object_get(&self->binn, key, type, pvalue, &read))) {
        self->pos += read;
        return CODE_SUCCESS;
    }
}

code_t serializer_end_read(serializer_t *self) {
    self->state = SERIALIZER_STATE_IDLE;

    return CODE_SUCCESS;
}