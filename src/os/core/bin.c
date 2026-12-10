#include "t3/core/bin.h"
#include "t3/core/log.h"
#include "t3/containers/core.h"
#include "t3/containers/hashtable.h"
#include "t3/math.h"


#define MAX_STRING_SIZE 1024
#define MIN_BUF_GROW_SIZE 32


// TODO: make this more generic, i.e. bit count, search for first 0 or 1, etc.
uint32_t mask_bit_index(uint32_t mask) {
    // Returns the index of the first bit set in the mask
    uint32_t index = 0;
    // shift right initially once, if the first bit is set, we want to return a 0 index
    mask >>= 1;

    while (mask > 0) {
        index++;
        mask >>= 1;
    }

    return index;
}

unsigned char reverse_bits8(unsigned char b)
{
    // https://stackoverflow.com/questions/2602823/in-c-c-whats-the-simplest-way-to-reverse-the-order-of-bits-in-a-byte
    // https://web.archive.org/web/20090413023416/http://www.inwap.com/pdp10/hbaker/hakmem/hacks.html#item167
    return (b * 0x0202020202ULL & 0x010884422010ULL) % 0x3ff;
}


// TODO: move datatype functions out of here
bool datatype_is_null(datatype_t datatype) {
    return datatype == DATATYPE_NULL;
}

bool datatype_is_bool(datatype_t datatype) {
    return datatype >= DATATYPE_BOOL && datatype < DATATYPE_INTEGER;
}

bool datatype_is_int(datatype_t datatype) {
    return datatype >= DATATYPE_INTEGER && datatype < DATATYPE_DECIMAL;
}

bool datatype_is_signed(datatype_t datatype) {
    if (datatype_is_int(datatype)) {
        return datatype >= DATATYPE_INT && datatype <= DATATYPE_INT64;
    } else if (datatype_is_decimal(datatype) || datatype_is_time(datatype)) {
        return true;
    }
    return false;
}

bool datatype_is_tuple(datatype_t datatype) {
    return datatype >= DATATYPE_TUPLE && datatype < DATATYPE_TIME;
}

bool datatype_is_decimal(datatype_t datatype) {
    return datatype >= DATATYPE_DECIMAL && datatype < DATATYPE_TUPLE;
}

bool datatype_is_time(datatype_t datatype) {
    return datatype >= DATATYPE_TIME && datatype < DATATYPE_STRING;
}

bool datatype_is_str(datatype_t datatype) {
    return datatype >= DATATYPE_STRING && datatype < DATATYPE_PTR;
}

bool datatype_is_ptr(datatype_t datatype) {
    return datatype >= DATATYPE_PTR && datatype < DATATYPE_OBJECT;
}

bool datatype_is_obj(datatype_t datatype) {
    return datatype >= DATATYPE_OBJECT && datatype < DATATYPE_CONTAINER;
}

bool datatype_is_buf(datatype_t datatype) {
    return datatype >= DATATYPE_BUF && datatype < DATATYPE_CONTAINER;
}

bool datatype_is_container(datatype_t datatype) {
    return datatype >= DATATYPE_CONTAINER && datatype < DATATYPE_LEN;
}

bool datatype_is_len(datatype_t datatype) {
    return datatype >= DATATYPE_LEN && datatype < DATATYPE_UNKNOWN;
}


bool datatype_is_scalar(datatype_t datatype) {
    return datatype_is_bool(datatype) || 
        datatype_is_int(datatype) || 
        datatype_is_decimal(datatype) || 
        datatype_is_time(datatype);
}

len_t datatype_get_size(datatype_t datatype, len_t size_hint, void *pvalue) {
    // TODO: pvalue sizes (string, etc.)
    if (datatype_is_null(datatype)) {
        return 0;
    } else if (datatype_is_bool(datatype)) {
        return sizeof(bool);
    } else if (datatype_is_int(datatype)) {
        switch (datatype) {
            case DATATYPE_INT8:
            case DATATYPE_UINT8:
                return sizeof(int8_t);
            case DATATYPE_INT16:
            case DATATYPE_UINT16:
                return sizeof(int16_t);
            case DATATYPE_INTEGER: // TODO: system word size?
            case DATATYPE_UINT:
            case DATATYPE_INT:
            case DATATYPE_INT32:
            case DATATYPE_UINT32:
                return sizeof(int32_t);
            case DATATYPE_INT64:
            case DATATYPE_UINT64:
                return sizeof(int64_t);
            case DATATYPE_ENUM:
                return sizeof(int); // TODO: enum size?
            default:
                warn("unknown or unimplemented integer datatype: %i", datatype);
                return size_hint;
        }
    } else if (datatype_is_decimal(datatype)) {
        switch (datatype) {
            case DATATYPE_FLOAT32:
                return sizeof(float);
            case DATATYPE_DECIMAL:
            case DATATYPE_FLOAT64:
            case DATATYPE_CURRENCY: // TODO: define currency type
                return sizeof(double);
            default:
                warn("unknown or unimplemented decimal datatype: %i", datatype);
                return size_hint;
        }
    } else if (datatype_is_tuple(datatype)) {
        switch (datatype) {
            // case DATATYPE_VECTOR2:
            //     return sizeof(vector2_t);
            default:
                warn("unknown or unimplemented tuple datatype: %i", datatype);
                return size_hint;
        }
    } else if (datatype_is_time(datatype)) {
        switch (datatype) {
            case DATATYPE_TIME:
                return sizeof(time_base_t);
            case DATATYPE_TICKS:
                return sizeof(ticks_t);
            case DATATYPE_TIME_PREC:
                return sizeof(time_prec_t);
#if OS_CAPS(CORE_TIME)
            // case DATATYPE_DATETIME:
            //     return sizeof(datetime_t);
            case DATATYPE_DATE:
                return sizeof(date_t);
            case DATATYPE_TIMESPAN:
                return sizeof(timespan_t);
#endif
            default:
                warn("unknown or unimplemented time datatype: %i", datatype);
                return size_hint;
        }
    } else if (datatype_is_str(datatype)) {
        switch (datatype) {
            case DATATYPE_STRING:
            case DATATYPE_SINGLE_STR:
            case DATATYPE_CURRENCY_STR:
                if (size_hint > 0) {
                    return size_hint;
                } else if (pvalue != NULL) {
                    return strnlen((char *)pvalue, MAX_STRING_SIZE);
                } else {
                    return sizeof(char*);
                }
            case DATATYPE_DOUBLE_STR:
                if (size_hint > 0) {
                    return size_hint * 2;
                } else if (pvalue != NULL) {
                    // TODO: double the size of the string?
                    len_t len = 0;
                    uint16_t *p = (uint16_t *)pvalue;
                    while (*(p + len) != 0 && len <= MAX_STRING_SIZE) {
                        len++;
                    }
                    if (len > MAX_STRING_SIZE) {
                        error(CODE_INVALID_DATATYPE, "double_str: unable to find null terminator in string after %u chars", MAX_STRING_SIZE);
                        return 0;
                    }
                    return len * 2;
                } else {
                    return sizeof(str_dbl_t*);
                }
            default:
                error(CODE_INVALID_DATATYPE, "datatype_get_size: invalid string datatype=%i", datatype);
                return 0;
        }
    } else if (datatype_is_ptr(datatype)) {
        return sizeof(void *);
    } else if (datatype_is_obj(datatype)) {
        if (size_hint > 0) {
            return size_hint;
        } else if (pvalue != NULL) {
             // same as sizeof(void *) unless we have some sort of runtime type info...
            return sizeof(pvalue);
        } else {
            return sizeof(void *);
        }
    } else if (datatype_is_buf(datatype)) {
        if (pvalue == NULL) {
            warn("datatype buf no pvalue provided");
            return sizeof(ibuf_t*);
        } else {
            ibuf_t *buf = (ibuf_t *)pvalue;
            if (buf == NULL) {
                error(CODE_NULL_REF, "datatype buf is null");
                return 0;
            }
            return buf->size;
        }
    } else if (datatype_is_container(datatype)) {
        if (pvalue == NULL) {
            warn("datatype container no pvalue provided");
            return sizeof(container_t*); // TODO: or just return 0? or sizeof(container_t)?
        } else {
            switch (datatype) {
                case DATATYPE_HASHTABLE:
                    return hashtable_get_size(pvalue);
                default:
                    container_t *container = (container_t *)pvalue;
                    if (container == NULL) {
                        error(CODE_NULL_REF, "datatype container is null");
                        return 0;
                    }
                    // TODO: implement get_count() delegate for containers?
                    return container->item_size * container->capacity;
            }
        }
    } else if (datatype_is_len(datatype)) {
        return (datatype - DATATYPE_LEN) / 8;
    } else {
        warn("unknown or unimplemented datatype: %i", datatype);
        return size_hint;
    }

    warn("datatype_get_size: unhandled datatype=%i", datatype);
    return 0;
}

bool datatype_is_valid(datatype_t datatype) {
    return (datatype > DATATYPE_NULL && datatype < DATATYPE_SPECIAL) ||
        (datatype > DATATYPE_SPECIAL && datatype < DATATYPE_UNKNOWN);
}

len_t datatype_get_len(datatype_t len_datatype, void *plen_value) {
    if (len_datatype == DATATYPE_LEN8) {
        return *(unsigned char *)plen_value;
    } else if (len_datatype == DATATYPE_LEN16) {
        return *(unsigned short *)plen_value;
    } else if (len_datatype == DATATYPE_LEN32) {
        return *(unsigned int *)plen_value;
    } else {
        error(CODE_INVALID_DATATYPE, "datatype_get_len: invalid datatype=%i", len_datatype);
        return 0;
    }
}

len_t datatype_calc_size(datatype_t len_datatype, void *plen_value, len_t member_size) {
    len_t len = datatype_get_len(len_datatype, plen_value);

    if (len == 0) {
        return 0;
    } else {
        return len * member_size;
    }
}

int datatype_compare(datatype_t datatype, void *a, void *b) {
    if (datatype_is_null(datatype)) {
        if (a == NULL && b == NULL) {
            return 0;
        } else if (a == NULL) {
            return -1;
        } else if (b == NULL) {
            return 1;
        } else {
            // shouldn't reach, means neither one is null... return 0? or a - b?
            error(CODE_INVALID_DATATYPE, "datatype_compare: null datatype but both values are not null");
            return 0;
        }
    } else if (datatype_is_bool(datatype) ||
        datatype_is_int(datatype) || 
        datatype_is_decimal(datatype) ||
        datatype_is_time(datatype)) {
        // numeric types can all be compared by value
        len_t size = datatype_get_size(datatype, 0, NULL);
        return memcmp(a, b, size);
    } else if (datatype_is_str(datatype)) {
        if (datatype == DATATYPE_DOUBLE_STR) {
            // is there a better way to compare double strings?
            len_t i = 0;
            len_t a_len = 0, b_len = 0;

            str_dbl_t *a_str = (str_dbl_t *)a;
            str_dbl_t *b_str = (str_dbl_t *)b;

            for (i = 0; i < MAX_STRING_SIZE; i++) {
                if (*(a_str + a_len) != 0) {
                    a_len++;
                }
                if (*(b_str + b_len) != 0) {
                    b_len++;
                }

                if (a_str == NULL && b_str == NULL) {
                    // we've found the end of both strings
                    break;
                }
            }

            if (i >= MAX_STRING_SIZE) {
                error(CODE_OVERFLOW, "double_str: string too long, max=%u", MAX_STRING_SIZE);
            }
            return a_len - b_len;
        } else {
            return strncmp(a, b, MAX_STRING_SIZE);
        }
    } else if (datatype_is_obj(datatype) || 
        datatype_is_container(datatype) || 
        datatype_is_ptr(datatype)) {
        // compare by address
        return a - b;
    } else if (datatype_is_len(datatype)) {
        // compare by type and value
        len_t len_a = datatype_get_len(datatype, a);
        len_t len_b = datatype_get_len(datatype, b);

        if (len_a == len_b) {
            // TODO: compare numeric values?
            // would need to go byte by byte depending on the size of the len datatype?
            // or just use a big if/else to determine the integer size, only one of a few cases
            // would be byte_order dependent
            return 0;
        } else {
            return len_a - len_b;
        }
    } else {
        // default to string compare
        error(CODE_UNIMPLEMENTED, "datatype_compare: unimplemented datatype=%i", datatype);
        return a - b;
    }
}

bool datatype_compare_predicate(void *item, void *args) {
    datatype_comparison_t *cmp = args;
    return datatype_compare(cmp->datatype, cmp->a, item) == 0;
}

#define INT64_FORMAT "%lli"

// TODO: maybe make a global scratchpad buffer for this? we have several places using their own local buffers
static char __strbuf[32] = {0};
// WARNING: this function uses a static buffer to store the string representation of the value
// so it is not thread-safe, and the buffer will be overwritten on the next call
// TODO: need to rethink this, probably the caller should provide the buffer and size
char *datatype_to_string(datatype_t datatype, void *pvalue, len_t size) {
    switch (datatype) {
        case DATATYPE_STRING:
            return (char *)pvalue;
        case DATATYPE_BOOL:
            // TODO: or just return 0/1?
            return *(bool *)pvalue ? "true" : "false";
        case DATATYPE_INT8:
            return (char[]) { *(signed char *)pvalue, '\0' };
        case DATATYPE_INT16:
            sprintf(__strbuf, "%hi", *(short *)pvalue);
            return __strbuf;
        case DATATYPE_INT32:
        case DATATYPE_INT:
            sprintf(__strbuf, "%i", *(int *)pvalue);
            return __strbuf;
        case DATATYPE_INT64:
            sprintf(__strbuf, "%li", *(long *)pvalue);
            return __strbuf;
        case DATATYPE_UINT8:
        case DATATYPE_LEN8:
            return (char[]) { *(unsigned char *)pvalue, '\0' };
        case DATATYPE_UINT16:
        case DATATYPE_LEN16:
            sprintf(__strbuf, "%hu", *(unsigned short *)pvalue);
            return __strbuf;
        case DATATYPE_UINT32:
        case DATATYPE_LEN32:
        case DATATYPE_UINT:
            sprintf(__strbuf, "%u", *(unsigned int *)pvalue);
            return __strbuf;
        case DATATYPE_UINT64:
        case DATATYPE_LEN64:
            sprintf(__strbuf, "%lu", *(unsigned long *)pvalue);
            return __strbuf;
        case DATATYPE_FLOAT32:
            sprintf(__strbuf, "%f", *(float *)pvalue);
            return __strbuf;
        case DATATYPE_FLOAT64:
            sprintf(__strbuf, "%lf", *(double *)pvalue);
            return __strbuf;
        case DATATYPE_PTR:
            sprintf(__strbuf, "*0x%p", pvalue);
            return __strbuf;
        default:
            // case DATATYPE_BLOB:
            // case DATATYPE_MAP:
            // case DATATYPE_LIST:
            // case DATATYPE_OBJECT:
            sprintf(__strbuf, "%.*s", size, (char *)pvalue);
            return __strbuf;
    }
}




//////////////////////// DATABOUNDS ////////////////////////
databounds_t databounds(len_t xoffset, len_t yoffset, len_t width, len_t height, databounds_behavior_t bounds_behavior) {
    return (databounds_t) { .xoffset = xoffset, .yoffset = yoffset, .width = width, .height = height };
}




void data_selection_reset(data_selection_t *selection) {
    if (selection == NULL) {
        return;
    }
    selection->width = 0;
    selection->height = 0;
    selection->bytes_per_unit = 0;
    selection->bounds.xoffset = 0;
    selection->bounds.yoffset = 0;
    selection->bounds.width = 0;
    selection->bounds.height = 0;
}

bool data_selection_is_valid(data_selection_t *selection) {
    return selection != NULL && selection->height > 0 && selection->width > 0;
}

void data_selection_mirror(data_selection_t *selection_dest, data_selection_t *selection_src) {
    if (selection_src == NULL || selection_dest == NULL) {
        return;
    }
    selection_dest->width = selection_src->width;
    selection_dest->height = selection_src->height;
    selection_dest->bytes_per_unit = selection_src->bytes_per_unit;
    selection_dest->bounds.xoffset = selection_src->bounds.xoffset;
    selection_dest->bounds.yoffset = selection_src->bounds.yoffset;
    selection_dest->bounds.width = selection_src->bounds.width;
    selection_dest->bounds.height = selection_src->bounds.height;
}



//////////////////////// DATA_SELECTION ////////////////////////
code_t ibuf_select(ibuf_t *buf, data_selection_t *selection, len_t row_width, uint8_t bytes_per_unit, len_t offset, databounds_t bounds) {
    selection->bounds = bounds;
    selection->width = row_width;
    selection->bytes_per_unit = bytes_per_unit;
    selection->offset = offset;
#if CAPS(CORE, MATH)
    divmodu32_result_t divmod = divmodu32(buf->size / bytes_per_unit, row_width);
    selection->height = (divmod.quotient + (divmod.remainder ? 1 : 0));
    if (divmod.remainder > 0) {
        warn("bin_writer_select: data size=%i is not a multiple of row_width=%i", buf->size, row_width);
    }
#else
    len_t b = (buf->size - selection->offset) / bytes_per_unit;
    len_t r = b % row_width;
    selection->height = ((b / row_width) + (r ? 1 : 0));
    if (r > 0) {
        warn("bin_writer_select: data size=%i is not a multiple of row_width=%i", buf->size, row_width);
    }
#endif

    // TODO: automatically move pos within bounds?
    return CODE_SUCCESS;
}

code_t bytes_select(bytes_t *bytes, data_selection_t *selection, len_t row_width, uint8_t bytes_per_unit, len_t offset, databounds_t bounds) {
    return ibuf_select(bytes->ibuf, selection, row_width, bytes_per_unit, offset, bounds);
}

code_t blob_select(blob_t *blob, data_selection_t *selection, len_t row_width, uint8_t bytes_per_unit, len_t offset, databounds_t bounds) {
    return ibuf_select(blob->ibuf, selection, row_width, bytes_per_unit, offset, bounds);
}





/********* IBUFFER *********/
static ibuf_t ibuf_EMPTY = { .buf = NULL, .size = 0 };


// __attribute__((malloc, malloc(ibuf_dispose, 1)))
ibuf_t *ibuf_alloc(len_t len, datatype_t datatype) {
    ibuf_t *self = MALLOC(sizeof(ibuf_t));
    validate_allocn(self);
    if_not_try(ibuf_init(self, MALLOC0(sizeof(byte_t) * len), len, datatype, true)) {
        FREE(self);
        self = NULL;
    }
    return self;
}

ibuf_t *ibuf_wrap(void *buf, len_t len, datatype_t datatype, bool allocd) {
    ibuf_t *self = MALLOC(sizeof(ibuf_t));
    ibuf_init(self, buf, len, datatype, allocd);
    return self;
}

ibuf_t *ibuf_from_memblock(memblock_t block, datatype_t datatype, bool allocd) {
    if (block.start == NULL || block.size == 0) {
        error(CODE_INVALID_ARGS, "ibuf_from_memblock: invalid block data or size");
        return NULL;
    }
    return ibuf_wrap(block.start, block.size, datatype, allocd);
}

ibuf_t *ibuf_from_sized_array(sized_array_t array, datatype_t datatype, bool allocd) {
    if (array.data == NULL || array.size == 0) {
        error(CODE_INVALID_ARGS, "ibuf_from_sized_array: invalid array data or size");
        return NULL;
    }
    return ibuf_wrap(array.data, array.size, datatype, allocd);
}

ibuf_t *ibuf_from_typed_array(typed_array_t array, bool allocd) {
    if (array.data == NULL || array.datatype == DATATYPE_UNKNOWN) {
        error(CODE_INVALID_ARGS, "ibuf_from_typed_array: invalid array data or type");
        return NULL;
    }
    return ibuf_wrap(array.data, datatype_get_size(array.datatype, 0, array.data), array.datatype, allocd);
}

code_t ibuf_init(ibuf_t *self, void *buf, len_t size, datatype_t datatype, bool allocd) {
    validate_not_null(self);
    
    self->buf = buf;
    self->size = size;
    self->allocd = allocd;
    self->datatype = datatype;

    if (buf == NULL && size > 0) {
        self->buf = MALLOC0(size);
        validate_alloc(self->buf);
        self->allocd = true;
    }

    // TODO: assume we want to 0 out the buffer?
    // memset(buf, 0, len);
    return CODE_SUCCESS;
}

code_t ibuf_write(ibuf_t *self, len_t insert_at, len_t len, void *buf) {
    validate_not_null(self);
    if (len == 0 || buf == NULL) {
        return CODE_NO_CHANGE;
    }

    if (insert_at + len > self->size) {
        return error(CODE_OUT_OF_BOUNDS, "ibuf_write: bytes %p: insert_at + len (%zu + %zu) exceeds size %zu", self, insert_at, len, self->size);
    }

    size_t data_size = datatype_get_size(self->datatype, 0, self->buf);

    memcpy(self->buf + insert_at * data_size, buf, len * data_size);
    return CODE_SUCCESS;
}

len_t ibuf_get_len(ibuf_t *buf) {
    if (buf == NULL) {
        return 0;
    }
    len_t type_size = datatype_get_size(buf->datatype, 0, buf->buf);

    if (type_size > 0) {
        return buf->size / type_size;
    } else {
        // TODO: error? treat it as 8-bit buffer?
        return buf->size;
    }
}

code_t ibuf_resize(ibuf_t *self, len_t new_len) {
    if (self == NULL || self == &ibuf_EMPTY) {
        return CODE_NULL_REF;
    }

    if (self->allocd) {
        void *new_buf = REALLOC0(self->buf, new_len);
        if (new_buf != NULL) {
            self->buf = new_buf;
            self->size = new_len;
            return CODE_SUCCESS;
        }
    } else {
        // TODO: need to alloc a new buffer and copy the data over
        void *new_buf = MALLOC(new_len);
        if (new_buf != NULL) {
            MEMCPY(new_buf, self->buf, self->size);
            MEMSET(new_buf + self->size, 0, new_len - self->size);
            self->buf = new_buf;
            self->size = new_len;
            self->allocd = true;
            return CODE_SUCCESS;
        }
    }
    return error(CODE_ALLOC_FAIL, "failed to resize ibuf %p from %i to %i bytes", self, self->size, new_len);
}

code_t ibuf_grow(ibuf_t *self, len_t add_len) {
    return ibuf_resize(self, self->size + add_len);
}

code_t ibuf_shrink(ibuf_t *self, len_t sub_len) {
    return ibuf_resize(self, self->size - sub_len);
}

// WARNING: ALLOCS
len_t ibuf_copy(ibuf_t *dest, ibuf_t *src, len_t start, len_t end) {
    if (src == NULL || dest == NULL){
        return 0;
    }

    if (end > src->size) {
        end = src->size;
    }

    if (start > end) {
        start = end;
    }

    len_t len = end - start;
    if (len > 0) {
        // ibuf_t *slice = MALLOC(sizeof(ibuf_t));
        dest->size = len;
        dest->buf = MALLOC(len);
        dest->allocd = true;
        memcpy(dest->buf, src->buf + start, len);
        return len;
    }
    
    return 0;
}

len_t ibuf_fill(byte_t *buf, len_t buf_size, len_t start, void *pattern, len_t pattern_size, len_t total_size_to_fill) {
    // set initial pattern
    len_t pos = start;

    if (buf_size > 0 && pos + total_size_to_fill > buf_size) {
        // truncate or error?
        total_size_to_fill = buf_size - pos;
    }
    
    memcpy(buf + pos, pattern, pattern_size);
    pos += pattern_size;

    while ((pos - start) < total_size_to_fill) {
        // take the existing pattern in the buffer and double it each time
        // until we reach the target size to fill
        if (pos + pattern_size > total_size_to_fill) {
            pattern_size = total_size_to_fill - pattern_size;
        }
        
        memcpy(buf + pos, buf + start, pattern_size);

        pos += pattern_size;

        // double the pattern in the buffer each iteration
        pattern_size *= 2;
    }

    return pos;
}

void ibuf_dispose(void *impl) {
    if (impl == NULL) return;

    ibuf_t *self = impl;
    if (self == NULL || self == &ibuf_EMPTY || self->buf == NULL) {
        return;
    }

    if (self->allocd) {
        self->allocd = false;
        FREE(self->buf);
    } else {
        error(CODE_FREE_FAIL, "bytes %p: buf:%p was not allocated", self, self->buf);
    }
    self->buf = NULL;
    // TRY_FREE(self);
}





//////////////////////// BYTES_T ////////////////////////
static bytes_t BYTES_EMPTY = { .buf = NULL, .size = 0 };


// __attribute__((malloc, malloc(bytes_dispose, 1)))
bytes_t *bytes_alloc(len_t len) {
    bytes_t *bytes = MALLOC(sizeof(bytes_t));
    validate_allocn(bytes);
    if_not_try(bytes_init(bytes, MALLOC0(sizeof(byte_t) * len), len, true)) {
        FREE(bytes);
        bytes = NULL;
    }
    return bytes;
}

bytes_t *bytes_wrap(byte_t *buf, len_t len, bool allocd) {
    bytes_t *bytes = MALLOC(sizeof(bytes_t));
    bytes_init(bytes, buf, len, allocd);
    return bytes;
}

code_t bytes_init(bytes_t *self, byte_t *buf, len_t len, bool allocd) {
    validate_not_null(self);
    self->ibuf = (ibuf_t *)self;
    return ibuf_init(self->ibuf, buf, len, DATATYPE_BYTE, allocd);
}

code_t bytes_write(bytes_t *self, len_t insert_at, len_t len, byte_t *buf) {
    validate_not_null(self);
    return ibuf_write(self->ibuf, insert_at, len, buf);
}

code_t bytes_resize(bytes_t *self, len_t new_len) {
    if (self == NULL || self == &BYTES_EMPTY) {
        return CODE_NULL_REF;
    }

    if (self->allocd) {
        byte_t *new_buf = REALLOC(self->buf, new_len);
        if (new_buf != NULL) {
            self->buf = new_buf;
            self->size = new_len;
            return CODE_SUCCESS;
        }
    } else {
        // TODO: need to alloc a new buffer and copy the data over
        byte_t *new_buf = MALLOC(new_len);
        if (new_buf != NULL) {
            memcpy(new_buf, self->buf, self->size);
            self->buf = new_buf;
            self->size = new_len;
            self->allocd = true;
            return CODE_SUCCESS;
        }
    }
    return CODE_ERROR;
}

code_t bytes_grow(bytes_t *self, len_t add_len) {
    return bytes_resize(self, self->size + add_len);
}

code_t bytes_shrink(bytes_t *self, len_t sub_len) {
    return bytes_resize(self, self->size - sub_len);
}

// WARNING: ALLOCS
len_t bytes_copy(bytes_t *dest, bytes_t *src, len_t start, len_t end) {
    if (src == NULL || dest == NULL){
        return 0;
    }

    if (end > src->size) {
        end = src->size;
    }

    if (start > end) {
        start = end;
    }

    len_t len = end - start;
    if (len > 0) {
        // bytes_t *slice = MALLOC(sizeof(bytes_t));
        dest->size = len;
        dest->buf = MALLOC(len);
        dest->allocd = true;
        memcpy(dest->buf, src->buf + start, len);
        return len;
    }
    
    return 0;
}

len_t bytes_fill(byte_t *buf, len_t buf_size, len_t start, byte_t *pattern, len_t pattern_size, len_t total_size_to_fill) {
    // set initial pattern
    if (buf == NULL) {
        error(CODE_NULL_REF, "bytes_fill: buf is null");
        return 0;
    } else if (pattern == NULL) {
        error(CODE_NULL_REF, "bytes_fill: pattern is null");
        return 0;
    } else if (start > buf_size) {
        error(CODE_OUT_OF_BOUNDS, "bytes_fill: start=%i is out of bounds for buf size=%i", start, buf_size);
        return 0;
    } else if (pattern_size == 0) {
        error(CODE_INVALID_SIZE, "bytes_fill: pattern_size is 0");
        return 0;
    } else if (buf_size == 0) {
        error(CODE_INVALID_SIZE, "bytes_fill: buf_size is 0");
        return 0;
    } else if (total_size_to_fill == 0) {
        error(CODE_INVALID_SIZE, "bytes_fill: total_size_to_fill is 0");
        return 0;
    }

    len_t pos = start;

    if (buf_size > 0 && pos + total_size_to_fill > buf_size) {
        // truncate or error?
        total_size_to_fill = buf_size - pos;
    }

    MEMCPY(buf + pos, pattern, pattern_size);
    pos += pattern_size;

    while ((pos - start) < total_size_to_fill) {
        // take the existing pattern in the buffer and double it each time
        // until we reach the target size to fill
        if (pos + pattern_size > total_size_to_fill) {
            pattern_size = total_size_to_fill - pattern_size;
        }

        MEMCPY(buf + pos, buf + start, pattern_size);

        pos += pattern_size;

        // double the pattern in the buffer each iteration
        pattern_size *= 2;
    }

    return pos;
}

void bytes_dispose(void *impl) {
    if (impl == NULL) return;

    bytes_t *self = impl;
    if (self == NULL || self == &BYTES_EMPTY || self->buf == NULL) {
        return;
    }

    if (self->allocd) {
        self->allocd = false;
        FREE(self->buf);
    } else {
        error(CODE_FREE_FAIL, "bytes %p: buf:%p was not allocated", self, self->buf);
    }
    self->buf = NULL;
    // FREE(self);
}






//////////////////////// BLOB_T ////////////////////////
static blob_t BLOB_EMPTY = { .buf = NULL, .size = 0 };


// __attribute__((malloc, malloc(bytes_dispose, 1)))
blob_t *blob_alloc(len_t len) {
    blob_t *blob = MALLOC(sizeof(blob_t));
    validate_allocn(blob);
    if_not_try(blob_init(blob, MALLOC0(sizeof(char) * len), len, true)) {
        FREE(blob);
        blob = NULL;
    }
    return blob;
}

blob_t *blob_wrap(char *buf, len_t len, bool allocd) {
    blob_t *blob = MALLOC(sizeof(blob_t));
    blob_init(blob, buf, len, allocd);
    return blob;
}

code_t blob_init(blob_t *self, char *buf, len_t len, bool allocd) {
    validate_not_null(self);
    self->ibuf = (ibuf_t *)self;
    return ibuf_init(self->ibuf, buf, len, DATATYPE_CHAR, allocd);
}

code_t blob_write(blob_t *self, len_t insert_at, len_t len, char *buf) {
    validate_not_null(self);
    return ibuf_write(self->ibuf, insert_at, len, buf);
}

code_t blob_resize(blob_t *self, len_t new_len) {
    if (self == NULL || self == &BLOB_EMPTY) {
        return CODE_NULL_REF;
    }

    if (self->allocd) {
        char *new_buf = REALLOC(self->buf, new_len);
        if (new_buf != NULL) {
            self->buf = new_buf;
            self->size = new_len;
            return CODE_SUCCESS;
        }
    } else {
        // TODO: need to alloc a new buffer and copy the data over
        char *new_buf = MALLOC(new_len);
        if (new_buf != NULL) {
            memcpy(new_buf, self->buf, self->size);
            self->buf = new_buf;
            self->size = new_len;
            self->allocd = true;
            return CODE_SUCCESS;
        }
    }
    return CODE_ERROR;
}

code_t blob_grow(blob_t *self, len_t add_len) {
    return blob_resize(self, self->size + add_len);
}

code_t blob_shrink(blob_t *self, len_t sub_len) {
    return blob_resize(self, self->size - sub_len);
}

// WARNING: ALLOCS
len_t blob_copy(blob_t *dest, blob_t *src, len_t start, len_t end) {
    if (src == NULL || dest == NULL){
        return 0;
    }

    if (end > src->size) {
        end = src->size;
    }

    if (start > end) {
        start = end;
    }

    len_t len = end - start;
    if (len > 0) {
        // blob_t *slice = MALLOC(sizeof(blob_t));
        dest->size = len;
        dest->buf = MALLOC(len);
        dest->allocd = true;
        memcpy(dest->buf, src->buf + start, len);
        return len;
    }
    
    return 0;
}

len_t blob_fill(char *buf, len_t buf_size, len_t start, char *pattern, len_t pattern_size, len_t total_size_to_fill) {
    // set initial pattern
    len_t pos = start;

    if (buf_size > 0 && pos + total_size_to_fill > buf_size) {
        // truncate or error?
        total_size_to_fill = buf_size - pos;
    }
    
    memcpy(buf + pos, pattern, pattern_size);
    pos += pattern_size;

    while ((pos - start) < total_size_to_fill) {
        // take the existing pattern in the buffer and double it each time
        // until we reach the target size to fill
        if (pos + pattern_size > total_size_to_fill) {
            pattern_size = total_size_to_fill - pattern_size;
        }
        
        memcpy(buf + pos, buf + start, pattern_size);

        pos += pattern_size;

        // double the pattern in the buffer each iteration
        pattern_size *= 2;
    }

    return pos;
}

void blob_dispose(void *impl) {
    if (impl == NULL) return;

    blob_t *self = impl;
    if (self == NULL || self == &BLOB_EMPTY || self->buf == NULL) {
        return;
    }

    if (self->allocd) {
        self->allocd = false;
        if (!TRY_FREE(self->buf)) {
            error(CODE_FREE_FAIL, "blob %p: buf:%p was not allocated", self, self->buf);
        }
    } else {
        warn("blob_dispose: buf:%p was not allocated, cannot", self, self->buf);
    }
    self->buf = NULL;
    // FREE(self);
}


static void __bin_sync(ibin_t *self) {
    if (self->follow_target != NULL) {
        data_selection_mirror(&self->selection, &self->follow_target->selection);
        self->pos = self->follow_target->pos;
    } else {
        data_selection_reset(&self->selection);
        self->pos = 0;
    }
}

code_t bin_follow(ibin_t *dest, ibin_t *src) {
    validate(dest != NULL);

    dest->follow_target = src;

    __bin_sync(dest);

    return CODE_SUCCESS;
}

code_t bin_unfollow(ibin_t *self) {
    validate(self != NULL);

    if (self->follow_target != NULL) {
        self->follow_target = NULL;

        __bin_sync(self);
        return CODE_SUCCESS;
    } else {
        return CODE_UNHANDLED;
    }
}



//////////////////////// BIN_READER ////////////////////////
bin_reader_t *bin_reader_create(ibuf_t *data, len_t len, databounds_behavior_t bounds_behavior) {
    bin_reader_t *self = MALLOC(sizeof(bin_reader_t));
    bin_reader_init(self, data, len, bounds_behavior);
    return self;
}

bin_reader_t *bin_reader_from(bin_writer_t *writer) {
    bin_reader_t *self = MALLOC(sizeof(bin_reader_t));
    bin_reader_init(self, writer->data, writer->len, writer->bounds_behavior);
    return self;
}

code_t bin_reader_init(bin_reader_t *self, ibuf_t *data, len_t len, databounds_behavior_t bounds_behavior) {
    validate_not_null(self);
    
    self->bounds_behavior = bounds_behavior;
    self->direction = DATA_DIRECTION_FORWARD;
    self->follow_target = NULL;
    self->selection = (data_selection_t) {0};
    self->data = NULL;
    self->pos = 0;

    if (data == NULL) {
        warn("bin_reader_init: data is NULL, allocating buffer of size %u", len);
        data = ibuf_alloc(len, DATATYPE_UINT8);
    }

    return try(bin_reader_change_buffer(self, data, len, true));
}

void bin_reader_reset(bin_reader_t *self, len_t len) {
    self->pos = 0;
    self->len = len;
}

code_t bin_reader_change_buffer(bin_reader_t *self, ibuf_t *data, len_t len, bool reset) {
    if (self->data == data) {
        return CODE_NO_CHANGE;
    }
    
    self->data = data;
    if (reset) {
        bin_reader_reset(self, len);
    } else {
        self->len = len;
        if (self->data == NULL && self->len > 0) {
            return error(CODE_OVERFLOW, "bin_reader_change_buffer: len=%i but data buffer is NULL", len);
        } else if (self->data != NULL && len > self->data->size) {
            return error(CODE_OVERFLOW, "bin_reader_change_buffer: len=%i > data->size=%i", len, data->size);
        }
    }
    return CODE_SUCCESS;
}

code_t bin_reader_select(bin_reader_t *self, len_t row_width, uint8_t bytes_per_unit, len_t offset, databounds_t bounds) {
    code_t result = ibuf_select(self->data, &self->selection, row_width, bytes_per_unit, offset, bounds);
    self->pos = offset;

    return result;
}

void bin_reader_deselect(bin_reader_t *self) {
    self->selection.height = 0;
    self->selection.width = 0;
    self->selection.bounds = (databounds_t) {0};
}

len_t bin_read_selection(bin_reader_t *self, len_t offset, len_t size, void *dest) {
    if (!data_selection_is_valid(&self->selection)) {
        error(CODE_INVALID_SELECTION, "bin_read_selection: invalid selection");
        return 0;
    }
    
    len_t row_len = self->selection.bounds.width;
    len_t row_bytes = row_len * self->selection.bytes_per_unit;

#if OS_CAPS(CORE_MATH)
    divmodu32_result_t divmod = divmodu32(self->pos, self->selection.bounds.width);
    len_t ypos = divmod.quotient;
    len_t xpos = divmod.remainder;
#else
    len_t ypos = self->pos / self->selection.bounds.width;
    len_t xpos = self->pos % self->selection.bounds.width;
#endif
    len_t buf_pos;
    len_t read = 0;
    
    while (ypos < self->selection.bounds.height) {
        while (xpos < row_len) {
            if (read >= size) {
                return CODE_SUCCESS;
            }

            if (offset > 0) {
                offset--;
            } else {
                buf_pos = self->selection.offset + ((((self->selection.bounds.yoffset + ypos) * self->selection.width) + (self->selection.bounds.xoffset + xpos)) * self->selection.bytes_per_unit);
                if (buf_pos >= self->data->size) {
                    return CODE_SUCCESS;
                }
                MEMCPY(dest + read, self->data->buf + buf_pos, self->selection.bytes_per_unit);
                read += self->selection.bytes_per_unit;
            }
            xpos++;
        }

        xpos = 0;
        ypos++;
    }
    return read;
}

code_t bin_read_datatype_into(bin_reader_t *self, datatype_t datatype, void *pvalue) {
    len_t size = datatype_get_size(datatype, 0, NULL);
    if (size > 0) {
        return bin_read_into(self, pvalue, size);
    } else {
        // TODO: complex types
        return CODE_UNIMPLEMENTED;
    }
}

// WARNING: ALLOCS
len_t bin_read_datatype(bin_reader_t *self, datatype_t datatype, ibuf_t *dest) {
    len_t size = datatype_get_size(datatype, 0, NULL);
    if (size > 0) {
        return bin_read(self, size, dest);
    } else {
        // TODO: complex types
        return 0;
    }
}

// WARNING: ALLOCS
len_t bin_read(bin_reader_t *self, len_t size, ibuf_t *dest) {
    if (((self->pos + size) > self->data->size)) {
        if (self->bounds_behavior == DATABOUNDS_EXPAND) {
            // TODO: does it make sense to grow here? or just return up to the end?
            len_t diff = size - (self->data != NULL ? self->data->size : 0);
            code_t result = ibuf_grow(self->data, diff > MIN_BUF_GROW_SIZE ? diff : MIN_BUF_GROW_SIZE);
            // code_t result = bytes_grow(self->data, self->len - self->data->size);
            if (result != CODE_SUCCESS) {
                return 0;
            }
        } else if (self->bounds_behavior == DATABOUNDS_WRAP) {
            // ibuf_t *slice = bytes_alloc(size);
            len_t rem = self->data->size - self->pos;
            dest->buf = MALLOC(size);
            dest->size = size;
            memcpy(dest->buf, self->data->buf + self->pos, rem);
            memcpy(dest->buf + rem, self->data->buf, size - rem);
            self->pos = rem;
            // TODO: allow len to be managed externally? assume its a ringbuf or something?
            return size;
        } else {
            return 0;
        }
    }
    
    len_t len = ibuf_copy(dest, self->data, self->pos, self->pos + size);
    self->pos += len;
    return len;
}

len_t bin_read_into(bin_reader_t *self, void *pvalue, len_t size) {
    if (((self->pos + size) > self->data->size)) {
        if (self->bounds_behavior == DATABOUNDS_EXPAND) {
            // // TODO: should we grow the buffer to the size of the data or just the size of the read?
            // // this only really makes sense for write operations, but we could do it here too
            // result = bytes_grow(self->data, self->data->size);
            // // code_t result = bytes_grow(self->data, self->len - self->data->size);
            // RETURN_ON_FAILURE;

            // TODO: same as truncate? just return up to the end?
            size = self->data->size - self->pos;
        } else if (self->bounds_behavior == DATABOUNDS_WRAP) {
            len_t avail = minu32(self->pos - self->data->size, self->len);
            len_t ncpy = 0;
            len_t total_read = 0;
            if (avail > 0) {
                // there is [ncpy] space available at the end of the buffer
                // read that first before wrapping around
                ncpy = minu32(avail, size);
                MEMCCPY(pvalue, self->data->buf + self->pos, ncpy, self->data->size);
                pvalue += ncpy;
                self->pos += ncpy;
                self->len -= ncpy;
                total_read += ncpy;
            } 

            if ((self->len - ncpy) < (size - ncpy)) {
                ncpy = self->len - ncpy;
                warn("bin_reader requested %u bytes, but only %u remain after wrapping", size, ncpy);
            } else {
                ncpy = minu32(size - ncpy, (self->len - ncpy));
            }

            if (ncpy > 0) {
                // data remains after wrapping, write the remainder
                MEMCCPY(pvalue, self->data->buf, ncpy, self->data->size);
                self->pos = ncpy;
                self->len -= ncpy;
                total_read += ncpy;
            } else {
                // shouldn't reach this, means our initial calculation was wrong
                warn("no data remains after wrapping buffer in bin_write");
            }
            
            // TODO: allow len to be managed externally? assume its a ringbuf or something?
            return total_read;
        } else if (self->bounds_behavior == DATABOUNDS_TRUNCATE) {
            size = self->data->size - self->pos;
        } else {
            error(CODE_OVERFLOW, "bin_reader requested %u bytes, but only %u remain", size, self->data->size - self->pos);
            return 0;
        }
    }

    MEMCPY(pvalue, self->data->buf + self->pos, size);
    self->pos += size;
    return size;
}

code_t bin_read_byte_into(bin_reader_t *self, void *out) {
    len_t read = bin_read_into(self, out, 1);
    if (read == 1) {
        return CODE_SUCCESS;
    } else if (read < 1) {
        return CODE_INSUFFICIENT_DATA;
    } else {
        return CODE_OVERFLOW;
    }
}

void bin_reader_dispose(void *impl) {
    if (impl == NULL) return;

    bin_reader_t *self = impl;
    ibuf_dispose(self->data);
    self->data = NULL;
    // TODO: should we free the struct itself? it's a general question about dispose behavior...
    // should dispose be expected to free only the contents of the struct? or the struct itself?
    // we don't always know that the struct was allocated with MALLOC, so it's a bit of a mess
    // maybe there should be more explicit functions for each type of dispose
    TRY_FREE(self);
}





//////////////////////// BIN_WRITER ////////////////////////
bin_writer_t *bin_writer_create(ibuf_t *data, len_t len, databounds_behavior_t bounds_behavior) {
    bin_writer_t *self = MALLOC(sizeof(bin_writer_t));
    bin_writer_init(self, data, len, bounds_behavior);
    return self;
}

bin_writer_t *bin_writer_from(bin_reader_t *reader) {
    bin_writer_t *self = MALLOC(sizeof(bin_writer_t));
    bin_writer_init(self, reader->data, reader->len, reader->bounds_behavior);
    return self;
}

code_t bin_writer_init(bin_writer_t *self, ibuf_t *data, len_t len, databounds_behavior_t bounds_behavior) {
    validate_not_null(self);

    self->bounds_behavior = bounds_behavior;
    self->direction = DATA_DIRECTION_FORWARD;
    self->follow_target = NULL;
    self->selection = (data_selection_t) {0};
    self->data = NULL;
    self->pos = 0;

    if (data == NULL) {
        warn("bin_writer_init: data is NULL, allocating buffer of size %u", len);
        data = ibuf_alloc(len, DATATYPE_UINT8);
    } 

    return try(bin_writer_change_buffer(self, data, len, true));
}

void bin_writer_reset(bin_writer_t *self, len_t len) {
    self->pos = 0;
    self->len = len;
    bin_writer_deselect(self);
}

code_t bin_writer_change_buffer(bin_writer_t *self, ibuf_t *data, len_t len, bool reset) {
    if (self->data == data) {
        return CODE_NO_CHANGE;
    }
    
    self->data = data;
    if (reset) {
        bin_writer_reset(self, len);
    } else {
        self->len = len;
        if (self->data == NULL && self->len > 0) {
            return error(CODE_OVERFLOW, "bin_writer_change_buffer: len=%i but data buffer is NULL", len);
        } else if (self->data != NULL && len > self->data->size) {
            return error(CODE_OVERFLOW, "bin_writer_init: len=%i > data->size=%i", len, data->size);
        }
    }
    return CODE_SUCCESS;
}

code_t bin_writer_select(bin_writer_t *writer, len_t row_width, uint8_t bytes_per_unit, len_t offset, databounds_t bounds) {
    code_t result = ibuf_select(writer->data, &writer->selection, row_width, bytes_per_unit, offset, bounds);
    writer->pos = offset;

    return result;
}

void bin_writer_deselect(bin_writer_t *writer) {
    writer->selection.height = 0;
    writer->selection.width = 0;
    writer->selection.bounds = (databounds_t) {0};
}

code_t bin_fill_selection(bin_writer_t *self, void *pattern, len_t pattern_size) {
    if (!data_selection_is_valid(&self->selection) || pattern_size == 0) {
        return CODE_INVALID_SELECTION;
    }
    
    if (pattern_size != self->selection.bytes_per_unit) {
        warn("bin_fill_selection: pattern size=%u is different than bytes_per_unit=%u", pattern_size, self->selection.bytes_per_unit);
    }
    
    if (self->selection.bounds.height > self->selection.bounds.width) {
        // TODO: this is pretty inefficient for vertical fills, i.e. a vline with a width of 1 has to 
        // do a fill call for each row of it's height to fill 1px at a time.
        // maybe there's a more efficient method for vertical fill and we can choose the best method based on the selection?
        // since memory is usually laid out horizontally, the trade-off for when this becomes more efficient
        // would need to be determined, but it probably wouldn't be as simple as height > width.
        // something like (height - width > VERTICAL_FILL_FACTOR(self->selection))
        // where VERTICAL_FILL_FACTOR is either a fixed or relative ratio of width to height
    }
    
    len_t row_len = self->selection.bounds.width;
    len_t row_bytes = self->selection.offset + (row_len * self->selection.bytes_per_unit);
    byte_t pattern_row[row_bytes];
    // fill a temp buf representing one full row of data
    bytes_fill(pattern_row, row_bytes, 0, pattern, pattern_size, row_bytes);

#if CAPS(CORE, MATH)
    divmodu32_result_t divmod = divmodu32(self->pos, self->selection.bounds.width);
    len_t ypos = divmod.quotient;
    len_t xpos = divmod.remainder;
#else
    len_t ypos = self->pos / self->selection.bounds.width;
    len_t xpos = self->pos % self->selection.bounds.width;
#endif
    len_t buf_pos;

    
    while (ypos < self->selection.bounds.height) {
        buf_pos = (((self->selection.bounds.yoffset + ypos) * self->selection.width) + (self->selection.bounds.xoffset + xpos)) * self->selection.bytes_per_unit;

        buf_pos = bytes_fill(self->data->buf, self->data->size, buf_pos, pattern_row, row_bytes, (row_len - xpos) * self->selection.bytes_per_unit);

        xpos = 0;
        ypos++;
    }
    return CODE_SUCCESS;
}

code_t bin_fill(bin_writer_t *self, void *pattern, len_t pattern_size, len_t total_size_to_fill) {
    if (data_selection_is_valid(&self->selection)) {
        return bin_fill_selection(self, pattern, pattern_size);
    } else {
        // TODO: should this start from self->pos or from 0 and fill regardless?
        self->pos = bytes_fill(self->data->buf, self->data->size, 0, pattern, pattern_size, total_size_to_fill);

        return CODE_SUCCESS;
    }
}

code_t bin_write(bin_writer_t *self, void *pvalue, len_t size) {
    if (self->selection.height > 0 && self->selection.width > 0) {
        // TODO: verify this works correctly as bin_fill_selection does
        // divmodu32_result_t divmod = divmodu32(self->pos, self->selection.bounds.width);
        // len_t ypos = divmod.quotient;
        // len_t xpos = divmod.remainder;
#if CAPS(CORE, MATH)
        divmodu32_result_t divmod = divmodu32(self->pos, self->selection.bounds.width);
        len_t ypos = divmod.quotient;
        len_t xpos = divmod.remainder;
#else
        len_t ypos = self->pos / self->selection.bounds.width;
        len_t xpos = self->pos % self->selection.bounds.width;
#endif
        len_t buf_pos = (ypos * self->selection.width) + self->selection.bounds.xoffset + xpos;
        len_t val_pos = 0;
        len_t xremain = self->selection.bounds.width - xpos;
        len_t bytes_to_write = xremain * self->selection.bytes_per_unit;

        while (xremain > 0) {
            if (val_pos + bytes_to_write > size) {
                bytes_to_write = size - val_pos;
                xremain = bytes_to_write / self->selection.bytes_per_unit;
            }
            
            memcpy(self->data->buf + buf_pos, pvalue + val_pos, bytes_to_write);
            val_pos += bytes_to_write;
            self->pos += xremain;

            if (val_pos >= size) {
                return CODE_SUCCESS;
            }

            ypos++;

            if (ypos >= self->selection.bounds.height) {
                return error(CODE_OVERFLOW, "bin_write reached end of selection bounds: ypos=%i >= height=%i", ypos, self->selection.bounds.height);
            } else if (self->pos >= self->len) {
                return error(CODE_OVERFLOW, "bin_write reached end of data: pos=%i >= len=%i", self->pos, self->len);
            }

            xpos = 0;
            xremain = self->selection.bounds.width;

            if (val_pos + xremain > size) {
                xremain = size - val_pos;
            }

            buf_pos = (ypos * self->selection.width) + self->selection.bounds.xoffset + xpos;
        }

        return CODE_SUCCESS;
    } else {
        if (self->data == NULL) {
            if (self->bounds_behavior == DATABOUNDS_EXPAND) {
                self->data = ibuf_alloc(max32(size, MIN_BUF_GROW_SIZE), DATATYPE_UINT8);
            } else {
                return error(CODE_NULL_REF, "bin_write: data is null and bounds_behavior is not DATABOUNDS_EXPAND");
            }
        }

        if ((self->pos + size) > self->data->size) {
            if (self->bounds_behavior == DATABOUNDS_EXPAND) {
                // TODO: expand strategy? e.g. DOUBLE, FIXED, NECESSARY, etc...
                len_t grow_amt = maxu32(MIN_BUF_GROW_SIZE, self->data->size);
                // len_t grow_amt = maxu32(MIN_BUF_GROW_SIZE, size - (self->data != NULL ? self->data->size : 0));
                len_t prev_size = self->data->size;
                try_fail(ibuf_grow(self->data, grow_amt));

                // the below appears to already be handled in ibuf_grow
                // if (self->direction == DATA_DIRECTION_FORWARD) {
                //     // TODO: in DATA_DIRECTION_REVERSE, should the buffer expand the opposite direction?
                //     // otherwise continuous writes will end up randomly separated when the buffer grows...
                //     len_t prev_size = self->data->size - grow_amt;
                //     // shift buffer contents to the end of the new buffer space
                //     memcpy(self->data->buf, self->data->buf + prev_size, grow_amt);
                //     // zero out the beginning of the buffer up to the point of the prev data
                //     memset(self->data->buf, 0, prev_size);
                // }
            } else if (self->bounds_behavior == DATABOUNDS_WRAP) {
                // TODO: implement DATA_DIRECTION_REVERSE
                len_t avail = self->pos - self->data->size;
                len_t ncpy = 0;
                if (avail > 0) {
                    // there is [ncpy] space available at the end of the buffer
                    // write that first before wrapping around
                    ncpy = minu32(avail, size);
                    memcpy(self->data->buf + self->pos, pvalue, ncpy);
                    pvalue += ncpy;
                    self->pos += ncpy;
                } 

                ncpy = minu32(size - ncpy, self->data->size);

                if (ncpy > 0) {
                    // data remains after wrapping, write the remainder
                    memcpy(self->data->buf, pvalue, ncpy);
                    self->pos = ncpy;
                    // self->len = minu32(self->len + ncpy, self->data->size);
                } else {
                    // shouldn't reach this, means our initial calculation was wrong
                    warn("no data remains after wrapping buffer in bin_write");
                }
                
                // TODO: allow len to be managed externally? assume its a ringbuf or something?
                return CODE_WRAPPED;
            } else {
                return CODE_OVERFLOW;
            }
        }

        if (self->direction == DATA_DIRECTION_FORWARD) {
            MEMCPY(self->data->buf + self->pos, pvalue, size);
            self->pos += size;
        } else {
            len_t end = self->data->size - 1;
            for (len_t i = 0; i < size; i++) {
                MEMCPY(self->data->buf + (end - self->pos), pvalue + i, 1);
                self->pos++;
            }
        }

        if (self->pos > self->len) {
            self->len = self->pos;
        }
        return CODE_SUCCESS;
    }
}

code_t  bin_write_byte(bin_writer_t *self, void* pvalue) {
    return bin_write(self, pvalue, 1);
}

void bin_writer_dispose(void *impl) {
    if (impl == NULL) return;

    bin_writer_t *self = impl;
    ibuf_dispose(self->data);
    self->data = NULL;
    // TODO: should we free the struct itself? it's a general question about dispose behavior...
    // should dispose be expected to free only the contents of the struct? or the struct itself?
    // we don't always know that the struct was allocated with MALLOC, so it's a bit of a mess
    // maybe there should be more explicit functions for each type of dispose
    TRY_FREE(self);
}

//////////////////////// BIN_STREAM ////////////////////////
static bin_reader_t *__bin_stream_reader(stream_t *stream) {
    return stream->input;
}

static bin_writer_t *__bin_stream_writer(stream_t *stream) {
    return stream->output;
}

static len_t __bin_stream_read(stream_t *stream, void *pdata, len_t size) {
    bin_reader_t *reader = __bin_stream_reader(stream);
    if (reader != NULL) {
        stream->state = STREAM_STATE_READING;
        len_t result = bin_read_into(reader, pdata, size);
        stream->state = STREAM_STATE_IDLE;

        // bin_writer_t *writer = stream->output;
        // if (writer != NULL && writer->data == reader->data) {
        //     writer->len = reader->len;
        //     writer->pos = reader->pos;
        // }
        
        return result;
    } else {
        error(CODE_INVALID_ACTION, "bin_stream_read: stream has no input");
        return 0;
    }
}

// WARNING: ALLOCS
len_t __bin_stream_read_to_end(stream_t *stream, ibuf_t *dest) {
    if (!stream->can_read(stream)) {
        return 0;
    }
    bin_reader_t *reader = __bin_stream_reader(stream);
    if (reader != NULL) {
        // TODO: assume we want to read the entire stream? or always go from current pos?
        if (stream->can_seek(stream, STREAM_CHANNEL_READ)) {
            stream->seek(stream, STREAM_CHANNEL_READ, 0, NULL);
        }
        stream->state = STREAM_STATE_READING;
        // TODO: return a copy of the data?
        // byte_t *data = bytes_view(reader->data, reader->pos, reader->len)->buf;
        ibuf_init(dest, MALLOC(reader->len), reader->len, reader->data->datatype, true);
        len_t len = ibuf_copy(dest, reader->data, 0, reader->len);
        stream->state = STREAM_STATE_IDLE;
        return len;
    } else {
        return 0;
    }
}

static code_t __bin_stream_write(stream_t *stream, void *pdata, len_t size) {
    bin_writer_t *writer = __bin_stream_writer(stream);
    bin_reader_t *reader = __bin_stream_reader(stream);
    if (writer != NULL) {
        bool no_buffers = reader != NULL && writer->data == NULL && reader->data == NULL;
        stream->state = STREAM_STATE_WRITING;
        code_t result = bin_write(writer, pdata, size);
        stream->state = STREAM_STATE_IDLE;

        if (reader != NULL) {
            if (no_buffers && writer->data != NULL) {
                // if we're writing to a new buffer that was created due to DATABOUNDS_EXPAND, 
                // and the reader has no buffer set either, set the reader to use the same buffer
                reader->data = writer->data;
            }
            if (reader->data == writer->data) {
                reader->len = writer->len;
                // reader->pos = writer->pos;
            }
        }
        
        return result;
    } else {
        return CODE_INVALID_ACTION;
    }
}

static code_t __bin_stream_read_byte(stream_t *stream, void *b) {
    return __bin_stream_read(stream, b, 1);
}

static code_t __bin_stream_write_byte(stream_t *stream, void *b) {
    return __bin_stream_write(stream, b, 1);
}

static bool __bin_stream_can_read(stream_t *stream) {
    bin_reader_t *reader = __bin_stream_reader(stream);
    return reader != NULL && reader->data != NULL && reader->data->size > 0 && 
        reader->len > 0 && (reader->pos < reader->len || reader->bounds_behavior != DATABOUNDS_ERROR);
}

static bool __bin_stream_can_write(stream_t *stream) {
    bin_writer_t *writer = __bin_stream_writer(stream);
    return writer != NULL && 
        (writer->bounds_behavior == DATABOUNDS_EXPAND ||
        (writer->data != NULL && 
        (writer->bounds_behavior != DATABOUNDS_ERROR || writer->pos < writer->data->size)));
}

static bool __bin_stream_can_seek(stream_t *stream, stream_channel_t channel) {
    if (channel == STREAM_CHANNEL_ANY) {
        return stream->input != NULL || stream->output != NULL;
    } else if (channel == STREAM_CHANNEL_INPUT) {
        return stream->input != NULL;
    } else if (channel == STREAM_CHANNEL_OUTPUT) {
        return stream->output != NULL;
    } else if (channel == STREAM_CHANNEL_ALL) {
        return stream->input != NULL && stream->output != NULL;
    } else {
        return false;
    }
}

static index_t __bin_stream_get_pos(stream_t *stream, stream_channel_t channel) {
    if (channel == STREAM_CHANNEL_INPUT || channel == STREAM_CHANNEL_ANY) {
        bin_writer_t *writer = __bin_stream_writer(stream);
        if (checkcs(writer != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_INPUT but writer is NULL")) {
            return writer->pos;
        }
    } else if (channel == STREAM_CHANNEL_OUTPUT) {
        bin_reader_t *reader = __bin_stream_reader(stream);
        if (checkcs(reader != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_OUTPUT but reader is NULL")) {
            return reader->pos;
        }
    } else if (channel == STREAM_CHANNEL_ALL) {
        bin_reader_t *reader = __bin_stream_reader(stream);
        bin_writer_t *writer = __bin_stream_writer(stream);

        if (checkcs(reader != NULL && writer != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_ALL but reader or writer is NULL")
            && checkcsf(reader->pos == writer->pos, CODE_INVALID_STATE, "bin_stream_get_pos: requested STREAM_CHANNEL_ALL but reader pos=%i != writer pos=%i", reader->pos, writer->pos)) {
            return writer->pos;
        }
    } else if (channel == STREAM_CHANNEL_NONE) {
        return error(CODE_INVALID_ARGS, "bin_stream_get_pos: requested STREAM_CHANNEL_NONE");
    }

    return -1;
}

static code_t __bin_stream_set_pos(stream_t *stream, stream_channel_t channel, len_t pos) {
    if (channel == STREAM_CHANNEL_ANY) {
        // would be kind of odd to not care which channel we're setting the pos for
        // so instead treat this as 'all available channels', only erroring if both are NULL
        bin_writer_t *writer = __bin_stream_writer(stream);
        if (writer != NULL) {
            writer->pos = pos;
        }
        bin_reader_t *reader = __bin_stream_reader(stream);
        if (reader != NULL) {
            reader->pos = pos;
        }
        if (reader == NULL && writer == NULL) {
            return error(CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_ANY but reader and writer are both NULL");
        }
    } else if (channel == STREAM_CHANNEL_INPUT) {
        bin_writer_t *writer = __bin_stream_writer(stream);
        if (checkcs(writer != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_INPUT but writer is NULL")) {
            writer->pos = pos;
        }
    } else if (channel == STREAM_CHANNEL_OUTPUT) {
        bin_reader_t *reader = __bin_stream_reader(stream);
        if (checkcs(reader != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_OUTPUT but reader is NULL")) {
            reader->pos = pos;
        }
    } else if (channel == STREAM_CHANNEL_ALL) {
        bin_writer_t *writer = __bin_stream_writer(stream);
        if (checkcs(writer != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_INPUT but writer is NULL")) {
            writer->pos = pos;
        }
        bin_reader_t *reader = __bin_stream_reader(stream);
        if (checkcs(reader != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_OUTPUT but reader is NULL")) {
            reader->pos = pos;
        }
        if (reader == NULL || writer == NULL) {
            return CODE_NULL_REF;
        }
    } else {
        return error(CODE_INVALID_ARGS, "bin_stream_get_pos: requested invalid channel %i", channel);
    }
    return CODE_SUCCESS;
}

static len_t __bin_stream_get_length(stream_t *stream, stream_channel_t channel) {
    if (channel == STREAM_CHANNEL_ANY) {
        // again, treat this like 'all available channels', only erroring if both are NULL
        // and aggregating the length of both channels if available
        len_t len = 0;
        bin_writer_t *writer = __bin_stream_writer(stream);
        if (writer != NULL) {
            len += writer->len;
        }
        bin_reader_t *reader = __bin_stream_reader(stream);
        if (reader != NULL) {
            if (writer == NULL || writer->data->buf != reader->data->buf) {
                len += reader->len;
            }
        }
        if (reader == NULL && writer == NULL) {
            error(CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_ANY but reader and writer are both NULL");
        }
    } else if (channel == STREAM_CHANNEL_INPUT) {
        bin_writer_t *writer = __bin_stream_writer(stream);
        if (checkcs(writer != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_INPUT but writer is NULL")) {
            return writer->len;
        }
    } else if (channel == STREAM_CHANNEL_OUTPUT) {
        bin_reader_t *reader = __bin_stream_reader(stream);
        if (checkcs(reader != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_OUTPUT but reader is NULL")) {
            return reader->len;
        }
    } else if (channel == STREAM_CHANNEL_ALL) {
        bin_reader_t *reader = __bin_stream_reader(stream);
        bin_writer_t *writer = __bin_stream_writer(stream);

        if (checkcs(reader != NULL && writer != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_ALL but reader or writer is NULL")
            && checkcsf(reader->pos == writer->pos, CODE_INVALID_STATE, "bin_stream_get_pos: requested STREAM_CHANNEL_ALL but reader pos=%i != writer pos=%i", reader->pos, writer->pos)) {
            return writer->len + reader->len;
        } else if (reader != NULL) {
            return reader->len;
        } else if (writer != NULL) {
            return writer->len;
        } else {
            // both null...
            return 0;
        }
    } else if (channel == STREAM_CHANNEL_NONE) {
        error(CODE_INVALID_ARGS, "bin_stream_get_pos: requested STREAM_CHANNEL_NONE");
    }

    return 0;
}

static len_t __bin_stream_get_size(stream_t *stream, stream_channel_t channel) {
    if (channel == STREAM_CHANNEL_ANY) {
        // again, treat this like 'all available channels', only erroring if both are NULL
        // and aggregating the length of both channels if available
        len_t size = 0;
        bin_writer_t *writer = __bin_stream_writer(stream);
        if (writer != NULL) {
            size += writer->data->size;
        }
        bin_reader_t *reader = __bin_stream_reader(stream);
        if (reader != NULL) {
            if (writer == NULL || writer->data->buf != reader->data->buf) {
                size += reader->data->size;
            }
        }
        if (reader == NULL && writer == NULL) {
            error(CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_ANY but reader and writer are both NULL");
        }
    } else if (channel == STREAM_CHANNEL_INPUT) {
        bin_writer_t *writer = __bin_stream_writer(stream);
        if (checkcs(writer != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_INPUT but writer is NULL")) {
            return writer->data->size;
        }
    } else if (channel == STREAM_CHANNEL_OUTPUT) {
        bin_reader_t *reader = __bin_stream_reader(stream);
        if (checkcs(reader != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_OUTPUT but reader is NULL")) {
            return reader->data->size;
        }
    } else if (channel == STREAM_CHANNEL_ALL) {
        bin_reader_t *reader = __bin_stream_reader(stream);
        bin_writer_t *writer = __bin_stream_writer(stream);

        if (checkcs(reader != NULL && writer != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_ALL but reader or writer is NULL")
            && checkcsf(reader->pos == writer->pos, CODE_INVALID_STATE, "bin_stream_get_pos: requested STREAM_CHANNEL_ALL but reader pos=%i != writer pos=%i", reader->pos, writer->pos)) {
            return writer->data->size + reader->data->size;
        } else if (reader != NULL) {
            return reader->data->size;
        } else if (writer != NULL) {
            return writer->data->size;
        } else {
            // both null...
            return 0;
        }
    } else if (channel == STREAM_CHANNEL_NONE) {
        error(CODE_INVALID_ARGS, "bin_stream_get_pos: requested STREAM_CHANNEL_NONE");
    }

    return 0;
}

static code_t __bin_stream_seek(stream_t *stream, stream_channel_t channel, len_t pos, void **pout) {
    if (channel == STREAM_CHANNEL_ANY) {
        // would be kind of odd to not care which channel we're setting the pos for
        // so instead treat this as 'all available channels', only erroring if both are NULL
        bin_writer_t *writer = __bin_stream_writer(stream);
        if (writer != NULL) {
            writer->pos = pos;
            if (pout != NULL) {
                *pout = writer->data->buf + pos;
            }
        }
        bin_reader_t *reader = __bin_stream_reader(stream);
        if (reader != NULL) {
            reader->pos = pos;
            if (pout != NULL) {
                *pout = writer->data->buf + pos;
            }
        }
        if (reader == NULL && writer == NULL) {
            error(CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_ANY but reader and writer are both NULL");
        }
    } else if (channel == STREAM_CHANNEL_INPUT) {
        bin_writer_t *writer = __bin_stream_writer(stream);
        validatecs(writer != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_INPUT but writer is NULL");
        writer->pos = pos;
        if (pout != NULL && writer->data != NULL && writer->data->buf != NULL) {
            *pout = writer->data->buf + pos;
        }
    } else if (channel == STREAM_CHANNEL_OUTPUT) {
        bin_reader_t *reader = __bin_stream_reader(stream);
        validatecs(reader != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_OUTPUT but reader is NULL");
        reader->pos = pos;
        if (pout != NULL && reader->data != NULL && reader->data->buf != NULL) {
            *pout = reader->data->buf + pos;
        }
    } else if (channel == STREAM_CHANNEL_ALL) {
        bin_writer_t *writer = __bin_stream_writer(stream);
        bin_reader_t *reader = __bin_stream_reader(stream);
        validatecs(writer != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_INPUT but writer is NULL");
        validatecs(reader != NULL, CODE_NULL_REF, "bin_stream_get_pos: requested STREAM_CHANNEL_OUTPUT but reader is NULL");

        writer->pos = pos;
        reader->pos = pos;

        if (pout != NULL) {
            // TODO: what the hell do we do here? return the writer or reader buffer?
            // if it's the same buffer, so it doesn't really matter, but it's a bit weird
            // and if they're different buffers, then what? return both? that's even weirder
            // this scenario is a bit of a mess
            if (reader->data != NULL && reader->data->buf != NULL) {
                *pout = reader->data->buf + pos;
            } else if (pout != NULL && writer->data != NULL && writer->data->buf != NULL) {
                *pout = writer->data->buf + pos;
            } else {
                // neither reader nor writer have a valid buffer
            }
        }
    } else {
        error(CODE_INVALID_ARGS, "bin_stream_get_pos: requested invalid channel %i", channel);
    }
    
    return CODE_SUCCESS;
}

stream_t *bin_stream_create(len_t size, databounds_behavior_t bounds_behavior, bool shared_read_write_buffer) {
    stream_t *stream = MALLOC(sizeof(stream_t));
    ibuf_t *read_or_shared_buf = NULL;
    ibuf_t *write_or_null_buf = NULL;
    
    if (shared_read_write_buffer) {
        // async means stream can have read and write operations going at 
        // the same time because they have independent buffers
        read_or_shared_buf = bytes_alloc(size)->ibuf;
        write_or_null_buf = bytes_alloc(size)->ibuf;
    } else {
        // synchronous stream means it can't read and write at the same time
        // because it shares a buffer
        ibuf_t *buf = bytes_alloc(size)->ibuf;
        read_or_shared_buf = buf;
        write_or_null_buf = buf;
    }

    bin_stream_init(stream, read_or_shared_buf, write_or_null_buf, bounds_behavior);

    return stream;
}

void bin_stream_init_bytes(stream_t *stream, bytes_t *read_or_shared_buf, ibuf_t *write_or_null_buf, databounds_behavior_t bounds_behavior) {
    bin_stream_init(stream, (ibuf_t *)read_or_shared_buf, write_or_null_buf, bounds_behavior);
}

void bin_stream_init_blob(stream_t *stream, blob_t *read_or_shared_buf, ibuf_t *write_or_null_buf, databounds_behavior_t bounds_behavior) {
    bin_stream_init(stream, (ibuf_t *)read_or_shared_buf, write_or_null_buf, bounds_behavior);
}

void bin_stream_init(stream_t *stream, ibuf_t *read_or_shared_buf, ibuf_t *write_or_null_buf, databounds_behavior_t bounds_behavior) {
    bin_reader_t *reader;
    bin_writer_t *writer;

    if (write_or_null_buf != NULL) {
        // async means stream can have read and write operations going at 
        // the same time because they have independent buffers
        reader = bin_reader_create(read_or_shared_buf, 0, bounds_behavior);
        writer = bin_writer_create(write_or_null_buf, 0, bounds_behavior);
    } else {
        // synchronous stream means it can't read and write at the same time
        // because it shares a buffer
        reader = bin_reader_create(read_or_shared_buf, 0, bounds_behavior);
        writer = bin_writer_create(read_or_shared_buf, 0, bounds_behavior);
    }

    bin_stream_init_from_readers(stream, reader, writer, bounds_behavior);
}

code_t bin_stream_change_buffers(stream_t *stream, ibuf_t *read_or_shared_buf, ibuf_t *write_or_null_buf, databounds_behavior_t bounds_behavior) {
    code_t result = CODE_SUCCESS;
    bin_reader_t *reader = stream->input;
    bin_writer_t *writer = stream->output;

    if (reader == NULL && writer == NULL) {
        return error(CODE_NULL_REF, "bin_stream_change_buffers: stream has no input or output");
    }
    
    if ((reader != NULL && reader->data != NULL) || (writer != NULL && writer->data != NULL)) {
        bin_stream_dispose(stream, true);
    }
    
    if (reader != NULL) {
        bin_reader_init(reader, read_or_shared_buf, 0, bounds_behavior);
    } else if (read_or_shared_buf != NULL) {
        error(CODE_NULL_REF, "bin_stream_change_buffers: stream has no input but read_or_shared_buf is not NULL");
        result = CODE_PARTIAL_SUCCESS;
    }
    
    if (writer != NULL) {
        if (write_or_null_buf == NULL) {
            // if no write buffer is provided, use the read buffer as a shared buffer
            write_or_null_buf = read_or_shared_buf;
        }
        bin_writer_init(writer, write_or_null_buf, 0, bounds_behavior);
    } else if (write_or_null_buf != NULL) {
        error(CODE_NULL_REF, "bin_stream_change_buffers: stream has no output but write_or_null_buf is not NULL");
        result = CODE_PARTIAL_SUCCESS;
    }

    return result;
}

void bin_stream_init_from_readers(stream_t *stream, bin_reader_t *reader, bin_writer_t *writer, databounds_behavior_t bounds_behavior) {
    stream_init(stream, NULL);
    stream->input = reader;
    stream->output = writer;
    stream->read_byte = __bin_stream_read_byte;
    stream->write_byte = __bin_stream_write_byte;
    stream->read = __bin_stream_read;
    stream->read_to_end = __bin_stream_read_to_end;
    stream->write = __bin_stream_write;
    stream->can_read = __bin_stream_can_read;
    stream->can_write = __bin_stream_can_write;
    stream->can_seek = __bin_stream_can_seek;
    stream->seek = __bin_stream_seek;
    stream->get_len = __bin_stream_get_length;
    stream->get_pos = __bin_stream_get_pos;
    stream->set_pos = __bin_stream_set_pos;
    stream->get_size = __bin_stream_get_size;
    stream->state = STREAM_STATE_INITIALIZED;

    stream->cfg.auto_expand = bounds_behavior == DATABOUNDS_EXPAND || bounds_behavior == DATABOUNDS_WRAP;
    stream->cfg.read_behavior = bounds_behavior == DATABOUNDS_ERROR ? STREAM_BEHAVIOR_ALL_OR_NOTHING : STREAM_BEHAVIOR_AVAILABLE;
    stream->cfg.write_behavior = bounds_behavior == DATABOUNDS_ERROR ? STREAM_BEHAVIOR_ALL_OR_NOTHING : STREAM_BEHAVIOR_AVAILABLE;
    stream->cfg.resizeable = true;
    stream->cfg.read_direction = reader ? reader->direction : DATA_DIRECTION_FORWARD;
    stream->cfg.write_direction = writer ? writer->direction : DATA_DIRECTION_FORWARD;
}

void bin_stream_init_from_rbuf(stream_t *stream, ring_buffer_t *rbuf) {
    if (rbuf->reader.bounds_behavior != rbuf->writer.bounds_behavior) {
        error(CODE_INVALID_PARAM, "bin_stream_init_from_rbuf: reader bounds_behavior=%i != writer bounds_behavior=%i", rbuf->reader.bounds_behavior, rbuf->writer.bounds_behavior);
    }
    bin_stream_init_from_readers(stream, &rbuf->reader, &rbuf->writer, rbuf->reader.bounds_behavior);
    stream->impl = rbuf;
}

static void __bin_stream_dispose(void *impl) {
    if (impl == NULL) return;

    stream_t *stream = impl;

    bin_reader_dispose(stream->input);
    bin_writer_dispose(stream->output);

    stream->input = NULL;
    stream->output = NULL;
    // TODO: should we free the struct itself? it's a general question about dispose behavior...
    // should dispose be expected to free only the contents of the struct? or the struct itself?
    // we don't always know that the struct was allocated with MALLOC, so it's a bit of a mess
    // maybe there should be more explicit functions for each type of dispose
    TRY_FREE(stream);
}

void bin_stream_dispose(stream_t *stream, bool keep_stream) {
    if (keep_stream) {
        bin_reader_t *reader = stream->input;
        bin_writer_t *writer = stream->output;

        if (reader != NULL && writer != NULL && reader->data == writer->data) {
            // shared buffer (or both null)
            if (reader->data != NULL) {
                bytes_dispose(reader->data);
                reader->data = NULL;
                writer->data = NULL;
            }
        } else {
            // individual buffers
            if (reader != NULL && reader->data != NULL) {
                bytes_dispose(reader->data);
                reader->data = NULL;
            }
            if (writer != NULL && writer->data != NULL) {
                bytes_dispose(writer->data);
                writer->data = NULL;
            }
        }
    } else {
        __bin_stream_dispose(stream);
    }
}




//////////////////////// RING_BUFFER ////////////////////////
ring_buffer_t *ring_buffer_create(bin_init_t *init) {
    
    ring_buffer_t *self = MALLOC(sizeof(ring_buffer_t));
    ring_buffer_init(self, init);
    return self;
}

code_t ring_buffer_init(ring_buffer_t *self, bin_init_t *init) {
    ibuf_t *buf = NULL;
    if (init != NULL && init->type != BIN_INIT_NONE) {
        if (init->type == BIN_INIT_ALLOC_SIZE) {
            buf = bytes_alloc(init->alloc_size)->ibuf;
        } else if (init->type == BIN_INIT_ALLOC_LEN) {
            buf = bytes_alloc(init->alloc_len.size * init->alloc_len.count)->ibuf;
        } else if (init->type == BIN_INIT_ALLOC_DATA) {
            buf = bytes_alloc(datatype_get_size(init->alloc_data.datatype, 
                init->alloc_data.size_hint, NULL) * init->alloc_data.len)->ibuf;
        } else if (init->type == BIN_INIT_BUF) {
            buf = init->buf;
        } else if (init->type == BIN_INIT_PTR) {
            buf = bytes_wrap(init->ptr.pdata, init->ptr.size, false)->ibuf;
        } else if (init->type == BIN_INIT_DATA) {
            buf = ibuf_wrap(init->data.pdata, init->data.len, init->data.datatype, false);
        } else {
            return error(CODE_INVALID_ARGS, "ring_buffer_init: unknown or unimplemented init type %i.", init->type);
        }
    }
    
    if (buf == NULL) {
        return error(CODE_INVALID_ARGS, "ring_buffer_init: invalid init type %i. ring_buffer requires an initial buffer, it does not grow automatically", init->type);
    }

    try_fail(bin_reader_init(&self->reader, buf, 0, DATABOUNDS_WRAP));
    try_fail(bin_writer_init(&self->writer, buf, 0, DATABOUNDS_WRAP));

    return CODE_SUCCESS;
}

bool ring_buffer_can_read(ring_buffer_t *self) {
    return self->reader.len > 0;
}

code_t ring_buffer_write(ring_buffer_t *self, void *pvalue, len_t len) {
    code_t result = CODE_SUCCESS;

    bin_write( &self->writer, pvalue, len);

    if (len > self->reader.data->size) {
        error(CODE_OVERFLOW, "ring_buffer_write: len=%i > reader.data->size=%i", len, self->reader.data->size);
        return CODE_OVERFLOW;
    }

    if (self->writer.pos >= self->writer.data->size) {
        self->writer.pos = 0;
    }

    if (self->writer.pos + len > self->writer.data->size) {
        // data will wrap around, break it into 2 parts
        len_t rem = self->writer.data->size - self->writer.pos;
        result = ring_buffer_write(self, pvalue, rem);
        RETURN_ON_FAILURE;

        pvalue += rem;
        rem = len - rem;
        result = ring_buffer_write(self, pvalue, rem);
        return result;
    } else {
        result = bin_write(&self->writer, pvalue, len);
        RETURN_ON_FAILURE;

        self->writer.pos += len;

        len_t rem = self->writer.data->size - self->reader.len;

        if ((self->reader.len + len) > self->reader.data->size) {
            warn("rbuf_write: unread data is being overwritten: reader.len=%i >= reader.data->size=%i", self->reader.len, self->reader.data->size);
        }
        
        self->reader.len = clampu32(self->reader.len + len, 0, self->reader.data->size);
        self->writer.len = clampu32(self->writer.len + len, 0, self->writer.data->size);

        if (self->reader.pos >= self->reader.data->size) {
            self->writer.pos = 0;
        }

        return CODE_SUCCESS;
    }
}

code_t ring_buffer_write_byte(ring_buffer_t *self, void *pvalue) {
    // if (self->writer.pos >= self->writer.data->size) {
    //     self->writer.pos = 0;
    // }
    code_t result = bin_write_byte(&self->writer, pvalue);
    RETURN_ON_FAILURE;

    if (self->reader.len < self->reader.data->size) {
        self->reader.len++;
        self->writer.len++;
    } else {
        // if (self->reader.pos >= self->reader.data->size) {
        //     self->writer.pos = 0;
        // }
        // self->reader.pos++;
        result = error(CODE_OVERFLOW, "ring_buffer_write_byte: unread data is being overwritten: reader[len=%i, pos=%i], writer[len=%i, pos=%i]", 
            self->reader.len, self->reader.pos, self->writer.len, self->writer.pos);
    }

    // indent(1);
    // debug("rbuf_write_byte(0x%x): writer[len=%i, pos=%i], reader[len=%i, pos=%i]", 
    //     value, self->writer.len, self->writer.pos, self->reader.len, self->reader.pos);
    // indent(-1);
    return result;
}

len_t ring_buffer_read(ring_buffer_t *self, void *pvalue, len_t len) {
    // TODO: implement using bin_read_into
    len_t read = bin_read_into(&self->reader, pvalue, len);

    self->reader.len -= read;
    self->writer.len -= read;

    return read;
}

code_t ring_buffer_read_byte(ring_buffer_t *self, void *pvalue) {
    if (self->reader.len > 0) {
        // if (self->reader.pos >= self->reader.data->size) {
        //     self->writer.pos = 0;
        // }
        code_t result = bin_read_byte_into(&self->reader, pvalue);
        RETURN_ON_FAILURE;

        self->reader.len--;
        self->writer.len--;

        // indent(1);
        // debug("rbuf_read_byte(0x%x): reader[len=%i, pos=%i], writer[len=%i, pos=%i]", 
        //     *pvalue, self->reader.len, self->reader.pos, self->writer.len, self->writer.pos);
        // indent(-1);
        
        return result;
    } else {
        return CODE_NO_DATA;
    }
}

len_t ring_buffer_get_len(ring_buffer_t *self, ring_buffer_dir_t dir) {
    if (dir == RING_BUFFER_DIR_READ) {
        return self->reader.len;
    } else if (dir == RING_BUFFER_DIR_WRITE) {
        return self->writer.len;
    } else {
        return error(CODE_INVALID_ARGS, "ring_buffer_get_len: invalid dir %i", dir);
    }
}






/********* BIN PRINTING *********/

static char __printb_buf[PRINTB_BUF_SIZE];
ibuf_t __printb_ibuf = {
    .buf = __printb_buf,
    .size = PRINTB_BUF_SIZE,
    .datatype = DATATYPE_CHAR,
    .allocd = false
};

static void __bin_print_bit(bit_order_t bit_order, byte_t *bytes, uint8_t byte, uint8_t bit) {
    if (bit_order == BIT_ORDER_MSB) {
        __printb_buf[(byte * 9) + bit] = (*bytes & (1 << bit)) > 0 ? '1' : '0';
    } else {
        __printb_buf[(byte * 9) + (7 - bit)] = (*bytes & (1 << bit)) > 0 ? '1' : '0';
    }
}

static void __bin_print_byte(bit_order_t bit_order, divmodu32_result_t divmod, byte_t *bytes, uint8_t byte, uint8_t bit) {
    for (int bit = 0; bit < (byte == divmod.quotient ? (divmod.remainder) : 8); bit++) {
        __bin_print_bit(bit_order, bytes, byte, bit);
    }
    bytes += 1;
    if (byte < divmod.quotient - 1) {
        __printb_buf[(byte * 9) + 8] = PRINTB_DEF_SPACE_CHAR;
    }
}

const char *bin(void *b, uint16_t bits, byte_order_t byte_order, bit_order_t bit_order) {
    // TODO: add byte_order option? 
    // TODO: add spacing/format option?
    if (bits > PRINTB_BUF_SIZE) {
        error(CODE_TRUNCATED, "bin buffer size %i is less than requested bits %i. result will be truncated.", PRINTB_BUF_SIZE, bits);
        bits = PRINTB_BUF_SIZE;
    } else if (bits == 0) {
        error(CODE_INVALID_ARGS, "requested bits is 0, no bits to convert");
        return NULL;
    }

    byte_t *bytes = (byte_t*)b;
    divmodu32_result_t divmod = divmodu32(bits, 8);

    if (byte_order == CFG_SYS_BYTE_ORDER) {
        for (int byte = 0; byte < divmod.quotient; byte++) {
            __bin_print_byte(bit_order, divmod, bytes, byte, 0);
            // for (int bit = 0; bit < (byte == divmod.quotient ? (7 - divmod.remainder) : 8); bit++) {
            //     __bin_print_bit(bit_order, bytes, byte, bit);
            // }
            // bytes += 1;
            // if (byte < divmod.quotient - 1) {
            //     bin_buf[(byte * 9) + 8] = BIN_DEF_SPACE_CHAR;
            // }
            bytes += 1;
        }
    } else {
        // need to reverse the byte order on the output
        for (int byte = divmod.quotient - 1; byte >= 0; byte--) {
            __bin_print_byte(bit_order, divmod, bytes, byte, 0);
            // for (int bit = 0; bit < (byte == divmod.quotient ? (7 - divmod.remainder) : 8); bit++) {
            //     __bin_print_bit(bit_order, bytes, byte, bit);
            // }
            // bytes += 1;
            // if (byte < divmod.quotient - 1) {
            //     bin_buf[(byte * 9) + 8] = BIN_DEF_SPACE_CHAR;
            // }
            bytes += 1;
        }
    } 

    if (divmod.remainder > 0) {
        __bin_print_byte(bit_order, divmod, bytes, divmod.quotient, 0);
    }

    __printb_buf[(((divmod.quotient) + (divmod.remainder > 0 ? 1 : 0)) * 9) - 1] = 0;

    if (divmod.remainder > 0) {
        for (int i = 0; i < (8 - divmod.remainder); i++) {
            // if less than 8 bits were printed, fill the remaining with 'x'
            // otherwise whatever was left in the buffer will be returned and it could be
            // inaccurate or uninitialized...
            __printb_buf[i] = 'x';
        }
    }

    return (const char *)__printb_buf;
}

const char *bin8(char b) {
    return bin(&b, 8, BYTE_ORDER_MSB, BIT_ORDER_LSB);
}




// ASS: these macros are used in printb functions and make assumptions about the naming
// convention of local args, specifically the config argument.
#define __PRINTB_CHARS_PER_BYTE (config->print_space ? 9 : 8)
#define __PRINTB_PREFIX_LEN (config->print_radix ? 2 : 0)

static int __printb_bit(byte_t *bytes, uint8_t ibyte, uint8_t bit, bin_writer_t *writer, printb_config_t *config) {
    if_try (bin_write_byte(writer, (*bytes & (1 << bit)) > 0 ? "1" : "0")) {
        // TODO: could be different lengths for different numeral systems
        return 1;
    }

    return -1;
    
    // if (bit_order == BIT_ORDER_LSB) {
    //     // little-endian stores the least-significant byte at the smallest address
    //     // so go in natural 0+ order
    //     bin_buf[__PRINTB_PREFIX_LEN + (ibyte * __PRINTB_CHARS_PER_BYTE) + bit] = (*bytes & (1 << bit)) > 0 ? '1' : '0';
    // } else {

    //     // big-endian stores the most significant byte of a word at the smallest memory address,
    //     // so reverse the order of the bits for display
    //     bin_buf[__PRINTB_PREFIX_LEN + (ibyte * __PRINTB_CHARS_PER_BYTE) + (7 - bit)] = (*bytes & (1 << bit)) > 0 ? '1' : '0';
    // }
}

static void __printb_byte(divmodu32_result_t *divmod, byte_t *bytes, int i, uint8_t ibyte, bin_writer_t *writer, printb_config_t *config) {
    bool reverse_order = false;

    if (config->src_bit_order == config->print_bit_order) {
        if (config->print_bit_order == BIT_ORDER_LSB) {
            reverse_order = true;
        }
    } else if (config->print_bit_order == BIT_ORDER_LSB) {
        reverse_order = true;
    }

    if (config->byte_group_size > 0 && config->byte_group_size % i == 0 && config->byte_group_chars[0] != 0) {
        // if we group bytes and this is the beginning of one, print the group start char
        bin_write_byte(writer, config->byte_group_chars);
    }

    if ((config->bit_group_size == 0 && i == 0) || 
        (config->bit_group_size >= 0 && config->byte_group_chars[0] != 0)) {
        // start a new bit group
        bin_write_byte(writer, config->bit_group_chars);
    }

    if (config->print_byte_numbers) {
        int written = snprintf(writer->data->buf + writer->pos, writer->data->size - writer->pos - 1, "%i:", ibyte);
        writer->len += written;
        writer->pos += written;
    }
    
    if (config->num_sys == NUMERAL_SYSTEM_BIN_BASE2) {
        if (reverse_order) {
            if (config->show_bit_order) {
                bin_write_byte(writer, "^");
            }
            for (int ibit = (config->bit_group_size - 1); ibit >= 0; ibit--) {
                __printb_bit(bytes, ibyte, ibit, writer, config);
            }
        } else {
            for (int ibit = 0; ibit < config->bit_group_size; ibit++) {
                __printb_bit(bytes, ibyte, ibit, writer, config);
            }
            if (config->show_bit_order) {
                bin_write_byte(writer, "^");
            }
        }
    } else {
        error(CODE_UNIMPLEMENTED, "printb: numeral system %i is not implemented", config->num_sys);
        return;
    }

    if ((config->bit_group_size == 0 && i == 0) || 
        (i < (divmod->quotient - 1)) || 
            (config->byte_group_size > 0 && 
            (config->byte_group_size % (i + 1)) == 0 && 
            config->byte_group_chars[1] != 0)) {
        // start a new bit group
        bin_write_byte(writer, config->bit_group_chars + 1);
    }

    // bytes += 1;
    if (i < (divmod->quotient - 1)) {
        if (config->byte_spacing > 0 && config->space_char != 0) {
            for (int ispace = 0; ispace < config->byte_spacing; ispace++) {
                bin_write_byte(writer, &config->space_char);
                // bin_buf[__PRINTB_PREFIX_LEN + (ibyte * __PRINTB_CHARS_PER_BYTE) + 8 + ispace] = config->space_char;
            }
        }
    }
}

char *printb(ptr_t b, len_t bits, printb_config_t *config) {
    if (config == NULL) {
        config = &PRINTB_CONFIG();
    }

    if (config->buf == NULL) {
        // if no buffer is provided, use the default buffer
        config->buf = &__printb_ibuf;
    }

    bin_writer_t writer;
    bin_writer_init(&writer, config->buf, 0, DATABOUNDS_TRUNCATE);

    if (bits > config->buf->size) {
        error(CODE_TRUNCATED, "printb buffer size %i is less than requested bits %i. result will be truncated.", config->buf->size, bits);
        bits = config->buf->size;
    } else if (bits == 0) {
        error(CODE_INVALID_ARGS, "requested bits is 0, no bits to convert");
        return NULL;
    }

    if (config->byte_group_size >= 0 && config->byte_group_chars[0] != 0) {
        bin_write_byte(&writer, config->byte_group_chars);
    }

    if (config->num_sys == NUMERAL_SYSTEM_BIN_BASE2) {
        if (config->print_radix) {
            bin_write(&writer, "0b", 2);
        }

        if (config->show_byte_order) {
            if (config->print_byte_order == BYTE_ORDER_LSB) {
                bin_write_byte(&writer, "<");
            } else {
                bin_write_byte(&writer, ">");
            }
        }

        if (config->bit_group_size < 0) {
            config->bit_group_size = 8;
        } else if (config->bit_group_size == 0) {
            config->bit_group_size = bits;
        } else if (config->bit_group_size > bits) {
            config->bit_group_size = 0;
            error(CODE_TRUNCATED, "printb bit_group_size %i is greater than requested bits %i. result will be truncated.", config->bit_group_size, bits);
        }

        byte_t *bytes = (byte_t*)b;

        divmodu32_result_t divmod;
        divmod = divmodu32(bits, config->bit_group_size);

        if (config->src_byte_order == config->print_byte_order) {
            if (config->print_byte_order == BYTE_ORDER_MSB) {
                for (int ibyte = divmod.quotient - 1; ibyte >= 0; ibyte--) {
                    __printb_byte(&divmod, bytes, (divmod.quotient - 1) - ibyte, ibyte, &writer, config);
                    bytes += 1;
                }
            } else  {
                for (int ibyte = 0; ibyte < divmod.quotient; ibyte++) {
                    __printb_byte(&divmod, bytes, ibyte, ibyte, &writer, config);
                    bytes += 1;
                }
            }
        } else {
            // if we store (the src) in the opposite format, then we need to reverse the byte order on the output
            // regardless of which byte order is which
            for (int ibyte = divmod.quotient - 1; ibyte >= 0; ibyte--) {
                __printb_byte(&divmod, bytes, (divmod.quotient - 1) - ibyte, ibyte, &writer, config);
                bytes += 1;
            }
        }

        if (config->byte_group_size == 0 && config->byte_group_chars[1] != 0) {
            bin_write_byte(&writer, config->byte_group_chars + 1);
        }

        bin_write_byte(&writer, '\0');
        // bin_buf[__PRINTB_PREFIX_LEN + ((bits / 8) * __PRINTB_CHARS_PER_BYTE) - 1] = 0;
    } else {
        error(CODE_UNIMPLEMENTED, "printb: numeral system %i is not implemented", config->num_sys);
        return NULL;
    }

    return writer.data->buf;
}