#include "t3/io/storage.h"
#include "t3/math.h"
#include "t3/core/bin.h"


#if OS_CAPS(IO_STORAGE)





#define __VALIDATE_PARTITION_ACTION(_part, _op, _action) \
if (_part->device == NULL) { \
    return error(CODE_NULL_REF, "storage_partition_"#_op": device is NULL");\
}\
if (_part->index > 0 && _part->bounds.start == NULL) {\
    return error(CODE_NULL_REF, "storage_partition_"#_op": start_Addr is NULL");\
}\
if (_part->size == 0) {\
    return error(CODE_INVALID_STATE, "storage_partition_"#_op": size is 0");\
}\
if (_part->device->interface->_op == NULL) {\
    return error(CODE_NULL_REF, "storage_partition_"#_op": interface->"#_op" is NULL");\
}\
if (!has_flags(_part->permissions, STORAGE_PARTITION_ACTION_##_action)) {\
    return error(CODE_ACCESS_DENIED, "storage_partition_"#_op": device does not have "#_op" permission");\
}

#define __VALIDATE_DEVICE_ACTION(_dev, _op, _action) \
if (_dev == NULL) { \
    error(CODE_NULL_REF, "storage_device_"#_op": device is NULL");\
    return 0;\
}\
if (_dev->interface->_op == NULL) {\
    error(CODE_NULL_REF, "storage_device_"#_op": interface->"#_op" is NULL");\
    return 0;\
}\
if (!has_flags(_dev->permissions, STORAGE_DEVICE_ACTION_##_action)) {\
    error(CODE_ACCESS_DENIED, "storage_device_"#_op": device does not have "#_op" permission");\
    return 0;\
}



const char *storage_device_type_to_string(storage_device_type_t type) {
#if CFG_IO_STORAGE_DEVICE_TYPE_NAMES
    switch (type) {
        __STORAGE_DEVICE_TYPE_LIST(STORAGE_DEVICE_TYPE, __ENUM_NAME)
        default: break;
    }
#endif
    return "?";
}



/********* STORAGE_ADDR *********/
// TODO: this assumes no mcu will ever start storage addressing at 0x00...
#define STORAGE_PTR_ABS_INVALID (storage_ptr_t)0x00000000
#define STORAGE_PTR_REL_INVALID (storage_ptr_t)0xFFFFFFFF
#define STORAGE_PTR_REL_START (storage_ptr_t)0x00000000

const storage_addr_t STORAGE_ADDR_NULL = {
    .device = NULL,
    .partition = NULL,
    .addressing = STORAGE_ADDRESSING_ABSOLUTE,
    .ptr = STORAGE_PTR_ABS_INVALID
};


bool storage_addr_is_null(storage_addr_t *addr) {
    return addr == NULL || addr == &STORAGE_ADDR_NULL ||
        (addr->addressing == STORAGE_ADDRESSING_ABSOLUTE && addr->ptr == STORAGE_PTR_ABS_INVALID);
}

bool storage_addr_is_invalid(storage_addr_t *addr) {
    if (addr == NULL || addr->device == NULL ||
        (addr->addressing == STORAGE_ADDRESSING_ABSOLUTE && addr->ptr == STORAGE_PTR_ABS_INVALID) ||
        (addr->addressing == STORAGE_ADDRESSING_RELATIVE && addr->ptr == STORAGE_PTR_REL_INVALID)) {
        return true;
    }
    
    if (addr->addressing == STORAGE_ADDRESSING_ABSOLUTE && (addr->ptr < addr->device->base_addr) ||
        ((uint32_t)addr->ptr >= (uint32_t)addr->device->base_addr + addr->device->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size)) {
        return true;
    }
    if (addr->addressing == STORAGE_ADDRESSING_RELATIVE && (addr->ptr < STORAGE_PTR_REL_START) ||
        ((uint32_t)addr->ptr >= addr->device->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size)) {
        return true;
    }
    return false;
}

bool storage_addr_is_valid(storage_addr_t *addr) {
    return !storage_addr_is_invalid(addr);
}

code_t storage_addr_validate(storage_addr_t *addr) {
    validate_seq(
        addr != NULL,
        addr->device != NULL);

    if (!storage_addr_is_valid(addr)) {
        return error(CODE_OUT_OF_BOUNDS, "storage_addr_validate: invalid address: %p", addr->ptr);
    }

    return CODE_SUCCESS;
}

storage_addr_t storage_addr_offset(storage_addr_t *addr, len_t offset) {
    return (storage_addr_t){.device = addr->device, .partition = addr->partition, .addressing = addr->addressing, .ptr = addr->ptr + offset};
}

storage_addr_t storage_partition_addr(storage_partition_t *partition, storage_addressing_t addressing, storage_ptr_t ptr) {
    return (storage_addr_t){.device = partition->device, .partition = partition, .addressing = addressing, .ptr = ptr};
}

storage_addr_t storage_partition_addr_rel(storage_partition_t *partition, storage_ptr_t ptr) {
    return (storage_addr_t){.device = partition->device, .partition = partition, .addressing = STORAGE_ADDRESSING_RELATIVE, .ptr = ptr};
}

storage_addr_t storage_partition_addr_abs(storage_partition_t *partition, storage_ptr_t ptr) {
    return (storage_addr_t){.device = partition->device, .partition = partition, .addressing = STORAGE_ADDRESSING_ABSOLUTE, .ptr = ptr};
}

storage_addr_t storage_device_addr(storage_device_t *device, storage_addressing_t addressing, storage_ptr_t ptr) {
    return (storage_addr_t){.device = device, .partition = NULL, .addressing = addressing, .ptr = ptr};
}

storage_addr_t storage_device_addr_rel(storage_device_t *device, storage_ptr_t ptr) {
    return (storage_addr_t){.device = device, .partition = NULL, .addressing = STORAGE_ADDRESSING_RELATIVE, .ptr = ptr};
}

storage_addr_t storage_device_addr_abs(storage_device_t *device, storage_ptr_t ptr) {
    return (storage_addr_t){.device = device, .partition = NULL, .addressing = STORAGE_ADDRESSING_ABSOLUTE, .ptr = ptr};
}

storage_addr_t storage_addr(storage_device_t *device, storage_partition_t *partition, storage_addressing_t addressing, storage_ptr_t ptr) {
    return (storage_addr_t){.device = device, .partition = partition, .addressing = addressing, .ptr = ptr};
}

storage_addr_t storage_addr_rel(storage_device_t *device, storage_partition_t *partition, storage_ptr_t ptr) {
    return (storage_addr_t){.device = device, .partition = partition, .addressing = STORAGE_ADDRESSING_RELATIVE, .ptr = ptr};
}

storage_addr_t storage_addr_abs(storage_device_t *device, storage_partition_t *partition, storage_ptr_t ptr) {
    return (storage_addr_t){.device = device, .partition = partition, .addressing = STORAGE_ADDRESSING_ABSOLUTE, .ptr = ptr};
}

storage_ptr_t storage_addr_to(storage_addr_t *addr, storage_addressing_t addressing) {
    if_not_validate_seq(
        addr != NULL,
        addr->device != NULL) {
        return addressing == STORAGE_ADDRESSING_ABSOLUTE ? STORAGE_PTR_ABS_INVALID : STORAGE_PTR_REL_INVALID;
    }
    
    if (addr->addressing == addressing) {
        return addr->ptr;
    } else if (addr->addressing == STORAGE_ADDRESSING_ABSOLUTE) {
        return storage_addr_to_rel(addr);
    } else if (addr->addressing == STORAGE_ADDRESSING_RELATIVE) {
        return storage_addr_to_abs(addr);
    } else {
        error(CODE_INVALID_STATE, "storage_addr_to: invalid addressing: %d", addr->addressing);
        return STORAGE_PTR_ABS_INVALID;
    }
}

storage_ptr_t storage_addr_to_abs(storage_addr_t *addr) {
    if_not_validate_seq(
        addr != NULL,
        addr->device != NULL) {
        return STORAGE_PTR_ABS_INVALID;
    }
    
    if (addr->addressing == STORAGE_ADDRESSING_ABSOLUTE) {
        return addr->ptr;
    } else {
        if (addr->partition != NULL) {
            return (storage_ptr_t)((uint32_t)addr->ptr + (uint32_t)addr->partition->bounds.start);
        } else {
            return (storage_ptr_t)((uint32_t)addr->ptr + (uint32_t)addr->device->base_addr);
        }
    }
}

storage_ptr_t storage_addr_to_rel(storage_addr_t *addr) {
    if_not_validate_seq(
        addr != NULL,
        addr->device != NULL) {
        return STORAGE_PTR_REL_INVALID;
    }
    
    if (addr->addressing == STORAGE_ADDRESSING_RELATIVE) {
        return addr->ptr;
    } else {
        if (addr->partition != NULL) {
            return (storage_ptr_t)((uint32_t)addr->ptr - (uint32_t)addr->partition->bounds.start);
        } else {
            return (storage_ptr_t)((uint32_t)addr->ptr - (uint32_t)addr->device->base_addr);
        }
    }
}

comparison_t storage_addr_compare(storage_addr_t *addr1, storage_addr_t *addr2) {
    if_not_validate_seq(
        addr1 != NULL,
        addr2 != NULL,
        addr1->device != NULL,
        addr2->device != NULL,
        addr1->device == addr2->device) {
        return COMPARISON_INVALID;
    }
    
    int64_t a = (int64_t)(uint32_t)storage_addr_to_abs(addr1);
    int64_t b = (int64_t)(uint32_t)storage_addr_to_abs(addr2);

    return (comparison_t)(b - a);
}





/********* STORAGE_BOUNDS *********/
const storage_bounds_t STORAGE_BOUNDS_NULL = {
    .device = NULL,
    .partition = NULL,
    .addressing = STORAGE_ADDRESSING_ABSOLUTE,
    .start = NULL,
    .end = NULL
};

bool storage_bounds_contains_addr(storage_bounds_t *self, storage_addr_t addr) {
    validate(self != NULL);

    storage_ptr_t ptr = storage_addr_to(&addr, self->addressing);

    // TODO: should 'contains' be inclusive or exclusive of start/end addrs? or add an arg to specify?
    return ptr >= self->start && ptr < self->end;
}

bool storage_bounds_contains(storage_bounds_t *self, storage_bounds_t *other) {
    if_not_validate_seq(
        self != NULL,
        other != NULL,
        self->device != NULL,
        other->device != NULL,
        self->device == other->device) {
        return false;
    }

    // the end of a bounds is exclusive, so compare the last byte of other
    storage_addr_t start = storage_addr(other->device, other->partition, other->addressing, other->start);
    storage_addr_t last = storage_addr(other->device, other->partition, other->addressing, other->end - 1);
    
    return other->end > other->start && storage_bounds_contains_addr(self, start) && storage_bounds_contains_addr(self, last);
}

storage_addr_t storage_bounds_start_addr(storage_bounds_t *self) {
    if_not_validate_seq(
        self != NULL,
        self->device != NULL) {
        return STORAGE_ADDR_NULL;
    }

    storage_addr_t addr = storage_addr(self->device, self->partition, self->addressing, self->start);
    return addr;
}

storage_addr_t storage_bounds_end_addr(storage_bounds_t *self) {
    if_not_validate_seq(
        self != NULL,
        self->device != NULL,
        self->end != NULL) {
        return STORAGE_ADDR_NULL;
    }

    storage_addr_t addr = storage_addr(self->device, self->partition, self->addressing, self->end);
    return addr;
}

vlen_t storage_bounds_get_offset_at(storage_bounds_t *self, storage_addr_t *addr) {
    if_not_validate_seq(
        self != NULL,
        self->device != NULL,
        self->end >= self->start) {
        return INDEX_INVALID;
    }

    storage_addr_t start_addr = storage_bounds_start_addr(self);
    int64_t offset = storage_addr_compare(addr, &start_addr);

    if (offset < 0) {
        error(CODE_OUT_OF_BOUNDS, "storage_bounds_get_offset_at: addr %p is before start %p", addr->ptr, start_addr.ptr);
        return INDEX_INVALID;
    }

    return offset;
}

storage_addr_t storage_bounds_get_addr_at(storage_bounds_t *self, storage_ptr_t rel_addr) {
    if_not_validate_seq(
        self != NULL,
        self->device != NULL,
        self->end >= self->start) {
        return STORAGE_ADDR_NULL;
    }

    if (rel_addr > self->end) {
        error(CODE_OUT_OF_BOUNDS, "storage_bounds_get_addr_from: rel_addr %p is out of bounds", rel_addr);
        return STORAGE_ADDR_NULL;
    }

    storage_addr_t addr = storage_addr(self->device, self->partition, self->addressing, self->start + (uint32_t)rel_addr);
    return addr;
}

storage_addr_t storage_bounds_get_addr_from(storage_bounds_t *self, len_t offset) {
    if_not_validate_seq(
        self != NULL,
        self->device != NULL,
        self->end >= self->start) {
        return STORAGE_ADDR_NULL;
    }

    if (offset > (self->end - self->start)) {
        error(CODE_OUT_OF_BOUNDS, "storage_bounds_get_addr_from: offset %p is out of bounds", offset);
        return STORAGE_ADDR_NULL;
    }

    storage_addr_t addr = storage_addr(self->device, self->partition, self->addressing, self->start + offset);
    return addr;
}

bool storage_bounds_overlap(storage_bounds_t *self, storage_bounds_t *other) {
    if_not_validate_seq(
        self != NULL,
        other != NULL,
        self->device != NULL,
        other->device != NULL,
        self->device == other->device) {
        return false;
    }

    storage_addr_t start = storage_addr(other->device, other->partition, other->addressing, other->start);
    storage_addr_t end = storage_addr(other->device, other->partition, other->addressing, other->end);
    
    return storage_bounds_contains_addr(self, start) || storage_bounds_contains_addr(self, end);
}

len_t storage_bounds_get_len(storage_bounds_t *self) {
    validate(self != NULL);
    validate(self->device != NULL);
    validate(self->end >= self->start);

    return (uint32_t)self->end - (uint32_t)self->start;
}

code_t storage_bounds_validate_alignment(storage_bounds_t *self) {
    if (storage_device_is_flash(self->device)) {
        len_t min_block_size = self->device->segment_sizes[self->device->primary_segment_unit].size;
        if (min_block_size == 0) {
            return error(CODE_INVALID_STATE, "storage_bounds_validate_alignment: device %s has no valid block size", self->device->name);
        } else if ((uint32_t)self->start % min_block_size != 0) {
            return error(CODE_OUT_OF_BOUNDS, "storage_bounds_validate_alignment: start address %p is not aligned to min_block_size %i", self->start, min_block_size);
        } else if ((uint32_t)self->end % min_block_size != 0) {
            return error(CODE_OUT_OF_BOUNDS, "storage_bounds_validate_alignment: end address %p is not aligned to min_block_size %i", self->end, min_block_size);
        }

        len_t bounds_len = storage_bounds_get_len(self);
        if (self->device != NULL && bounds_len > self->device->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size) {
            return error(CODE_OUT_OF_BOUNDS, "storage_bounds_validate_alignment: bounds length %u is greater than device size %u", bounds_len, self->device->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size);
        } else if (self->partition != NULL && bounds_len > self->partition->size) {
            return error(CODE_OUT_OF_BOUNDS, "storage_bounds_validate_alignment: bounds length %u is greater than partition size %u", bounds_len, self->partition->size);
        } else if (bounds_len % min_block_size != 0) {
            return error(CODE_OUT_OF_BOUNDS, "storage_bounds_validate_alignment: size %u is not aligned to min_block_size %i", bounds_len, min_block_size);
        }
    }
    return CODE_SUCCESS;
}

code_t storage_bounds_validate(storage_bounds_t *self, bool allow_cross_partition) {
    validate_seq(
        self != NULL,
        self->device != NULL,
        self->end >= self->start,
        self->device->base_addr != NULL);

    if (self->addressing == STORAGE_ADDRESSING_ABSOLUTE) {
        validate(self->start >= self->device->base_addr);
        validate(self->end >= self->device->base_addr && (uint32_t)self->end < storage_device_get_size(self->device));
    } else if (self->addressing == STORAGE_ADDRESSING_RELATIVE) {
        validate(self->start >= STORAGE_PTR_REL_START);
        validate(self->end >= STORAGE_PTR_REL_START && (uint32_t)self->end < storage_device_get_size(self->device));
    } else {
        return error(CODE_INVALID_STATE, "storage_bounds_validate: invalid addressing %d", self->addressing);
    }

    if (!allow_cross_partition) {
        // ensure the bounds do not span across multiple partitions
        storage_partition_t *start_partition = NULL;
        storage_partition_t *end_partition = NULL;
        storage_device_get_partition_at(self->device, storage_addr(self->device, self->partition, self->addressing, self->start), &start_partition);
        storage_device_get_partition_at(self->device, storage_addr(self->device, self->partition, self->addressing, self->end), &end_partition);

        validate_seq(
            start_partition != NULL,
            end_partition != NULL,
            start_partition->device == self->device,
            end_partition->device == self->device,
            start_partition == end_partition
        );
    }
    
    return CODE_SUCCESS;
}

code_t storage_bounds_init(storage_bounds_t *self, storage_device_t *device, storage_partition_t *partition, 
    storage_addressing_t addressing, storage_ptr_t start, storage_ptr_t end) {
    validate_seq(
        self != NULL,
        device != NULL,
        start != end,
        device != NULL || partition != NULL,
        partition == NULL || device == NULL || partition->device == device,
    );

    self->device = device ? device : partition->device;
    self->partition = partition;
    self->addressing = addressing;
    self->start = start;
    self->end = end;

    return CODE_SUCCESS;
}

code_t storage_device_bounds_init(storage_bounds_t *self, storage_device_t *device, storage_addressing_t addressing, 
    storage_ptr_t start, storage_ptr_t end) {
    return storage_bounds_init(self, device, NULL, addressing, start, end);
}

code_t storage_partition_bounds_init(storage_bounds_t *self, storage_partition_t *partition, storage_addressing_t addressing, 
    storage_ptr_t start, storage_ptr_t end) {
    return storage_bounds_init(self, partition->device, partition, addressing, start, end);
}

storage_bounds_t storage_bounds(storage_device_t *device, storage_partition_t *partition, storage_addressing_t addressing, 
    storage_ptr_t start, storage_ptr_t end) {
    storage_bounds_t bounds;
    if_not_try(storage_bounds_init(&bounds, device, partition, addressing, start, end)) {
        return STORAGE_BOUNDS_NULL;
    }
    return bounds;
}

storage_bounds_t storage_device_bounds(storage_device_t *device, storage_addressing_t addressing, 
    storage_ptr_t start, storage_ptr_t end) {
    storage_bounds_t bounds;
    if_not_try(storage_bounds_init(&bounds, device, NULL, addressing, start, end)) {
        return STORAGE_BOUNDS_NULL;
    }
    return bounds;
}

storage_bounds_t storage_partition_bounds(storage_partition_t *partition, storage_addressing_t addressing, 
    storage_ptr_t start, storage_ptr_t end) {
    storage_bounds_t bounds;
    if_not_try(storage_bounds_init(&bounds, partition->device, partition, addressing, start, end)) {
        return STORAGE_BOUNDS_NULL;
    }
    return bounds;
}





/********* STORAGE_OP *********/
void storage_op_reset(storage_op_t *self) {
    if (self == NULL) {
        return;
    }
    self->partition_action = STORAGE_PARTITION_ACTION_NOP;
    self->device_action = STORAGE_DEVICE_ACTION_NOP;
    self->src_addr = STORAGE_ADDR_NULL;
    self->dest_addr = STORAGE_ADDR_NULL;
    self->offset = 0;
    self->len = 0;
}

code_t storage_op_validate(storage_op_t *self) {
    validate_seq(
        self != NULL,
        self->device != NULL,
        self->src_addr.ptr != NULL,
        self->dest_addr.ptr != NULL,
        self->len > 0
    );

    code_t result = CODE_SUCCESS;

    if (self->device == NULL) {
        result = error(CODE_NULL_REF, "storage_op_validate: device is NULL");
    }


    
    if (self->src_addr.ptr == NULL) {
        result = error(CODE_NULL_REF, "storage_op_validate: src_addr is NULL");
    }
    if (self->dest_addr.ptr == NULL) {
        result = error(CODE_NULL_REF, "storage_op_validate: dest_addr is NULL");
    }

    return result;
}

code_t storage_op_init(storage_device_t *device, storage_op_t *self, storage_partition_action_t partition_action, 
    storage_device_action_t device_action, storage_addr_t src_addr, storage_addr_t dest_addr, 
    len_t offset, len_t len) {
    validate_seq(
        self != NULL,
        device != NULL,
    );

    self->partition_action = partition_action;
    self->device_action = device_action;
    self->src_addr = src_addr;
    self->dest_addr = dest_addr;
    self->offset = offset;
    self->len = len;
    self->device = device;

    return storage_op_validate(self);
}








/********* STORAGE_PARTITION *********/
code_t storage_partition_init(storage_partition_t *self, const char *name, slen_t index, 
    storage_ptr_t base_addr, size_t partition_size, storage_device_t *device, 
    storage_partition_action_t permissions, storage_partition_flags_t flags) {
    validate_seq(
        self != NULL,
        partition_size > 0,
        device != NULL
    );

    self->device = device;
    self->name = name ? name : "NON";
    self->index = index;
    self->size = partition_size;
    self->permissions = permissions;
    self->flags = flags;
    try_fail(storage_partition_bounds_init(&self->bounds, self, STORAGE_ADDRESSING_ABSOLUTE, base_addr, base_addr + partition_size));

    code_t result = CODE_SUCCESS;

    // TODO: currently, storage_device expects partitions to be initialized first, and then passed in to init_storage_device
    // therefore, we can't really validate the partition here since we don't yet know the device specs...
    // would be nice if they initialized independently and then we could validate the partition here
    // but then we would need to do a second init pass on the device to add the partitions
    // if (self->size < device->sector_size) {
    //     return error(CODE_INVALID_PARAM, "storage_partition_init: partition size %u is smaller than sector size %u", self->size, device->sector_size);
    // }

    // if (self->size % device->block_size != 0) {
    //     result = error(CODE_INVALID_PARAM, "storage_partition_init: partition size %u is not aligned to block size %u", self->size, device->block_size);
    // }
    // if (self->size % device->sector_size != 0) {
    //     result = error(CODE_INVALID_PARAM, "storage_partition_init: partition size %u is not aligned to sector size %u", self->size, device->sector_size);
    // }
    // if (self->size % device->page_size != 0) {
    //     result = error(CODE_INVALID_PARAM, "storage_partition_init: partition size %u is not aligned to page size %u", self->size, device->page_size);
    // }
    

    if (result != CODE_SUCCESS) {
        return CODE_PARTIAL_SUCCESS;
    }

    return CODE_SUCCESS;
}

static code_t __storage_partition_validate(storage_partition_t *self) {
    validate_seq(
        self != NULL,
        self->device != NULL,
        self->size > 0
    );
    
    code_t result = CODE_SUCCESS;
    
    try_fail(storage_bounds_validate(&self->bounds, false));

    len_t min_block_size = self->device->segment_sizes[self->device->primary_segment_unit].size;
    if (min_block_size == 0) {
        result = error(CODE_INVALID_STATE, "storage_partition_validate: device %s has no valid block size", self->device->name);
    }

    if (self->size < min_block_size) {
        result = error(CODE_INVALID_STATE, "storage_partition_validate: partition %u size %i is less than min_block_size %i", self->index, self->size, min_block_size);
    }

    // TODO: need to ensure this works for all devices... the definition of block/sector/page seems to be
    // somewhat variable across devices and what we really need to know is the minimum erasable unit
    // and the minimum programmable unit

    // check the aligment of the start of the partition
    if (self->index == 0) {
        // TODO: verify start addr is aligned to the flash block start... needs to happen in hal...
        if (self->bounds.addressing == STORAGE_ADDRESSING_ABSOLUTE && self->bounds.start != self->device->base_addr) {
            result = error(CODE_INVALID_STATE, "storage_partition_validate: partition %u with start address %p is not aligned to device base address %p", self->index, self->bounds.start, self->device->base_addr);
        } else if (self->bounds.addressing == STORAGE_ADDRESSING_RELATIVE && self->bounds.start != STORAGE_PTR_REL_START) {
            result = error(CODE_INVALID_STATE, "storage_partition_validate: partition %u with start address %p is not aligned to device base address %p", self->index, self->bounds.start, self->device->base_addr);
        } else {
            result = error(CODE_INVALID_STATE, "storage_partition_validate: partition %u with start address %p has invalid addressing %d", self->index, self->bounds.start, self->bounds.addressing);
        }
    } else {
        uint32_t offset = self->bounds.start - self->device->partitions[0].bounds.start;
        divmodu32_result_t divmod = divmodu32(offset, min_block_size);
        if (divmod.remainder != 0) {
            if (self->size > divmod.remainder) {
                // align the start address to the next sector start
                self->bounds.start += divmod.remainder;
                self->size -= divmod.remainder;
                warn("storage_partition_validate: partition %u with start address %p is not a multiple of min_block_size %i. start_addr will be aligned to the next block start leaving %u bytes stranded.", self->index, self->bounds.start, min_block_size, divmod.remainder);
            } else {
                result = error(CODE_INVALID_STATE, "storage_partition_validate: partition %u with start address %p is too small to align with min_block_size", self->index, self->bounds.start, min_block_size, divmod.remainder);
            }
        }
    }
    
    // check the aligment of the end of the partition
    divmodu32_result_t divmod = divmodu32(self->size, min_block_size);
    if (divmod.remainder != 0) {
        if (self->size > divmod.remainder) {
            self->size -= divmod.remainder;
            warn( "storage_partition_validate: partition_size %i is not a multiple of min_block_size %i. partition_size will be aligned to the last block end leaving %u bytes stranded.", self->index, self->size, min_block_size, divmod.remainder);
        } else {
            result = error(CODE_INVALID_STATE, "storage_partition_validate: partition %u with start address %p is too small to align with min_block_size", self->index, self->bounds.start, min_block_size, divmod.remainder);
        }
    }

    // if (self->size % self->device->block_size != 0) {
    //     result = error(CODE_INVALID_PARAM, "storage_partition_validate: partition size %u is not aligned to block size %u", self->size, min_block_size);
    // }
    if (self->size % min_block_size != 0) {
        result = error(CODE_INVALID_PARAM, "storage_partition_validate: partition size %u is not aligned to min_block_size %u", self->size, min_block_size);
    }
    // if (self->size % self->device->page_size != 0) {
    //     result = error(CODE_INVALID_PARAM, "storage_partition_validate: partition size %u is not aligned to page size %u", self->size, device->page_size);
    // }

    return result;
}

code_t storage_partition_validate_addr(storage_partition_t *self, storage_addr_t *addr, uint32_t offset, len_t len) {
    validate_seq(
        self != NULL,
        self->device != NULL,
        addr->device == self->device,
        self->size > 0
    );

    storage_addr_t start = storage_addr_offset(addr, offset);

    if (!storage_bounds_contains_addr(&self->bounds, start)) {
        return error(CODE_OUT_OF_BOUNDS, "storage_partition_verify_addr: addr %p is out of bounds", addr->ptr);
    }

    if (len > 0) {
        // check the last byte of the range, the end itself is exclusive
        storage_addr_t end = storage_addr_offset(&start, len - 1);
        if (!storage_bounds_contains_addr(&self->bounds, end)) {
            return error(CODE_OUT_OF_BOUNDS, "storage_partition_verify_addr: addr %p is out of bounds", addr->ptr);
        }
    }

    return CODE_SUCCESS;
}

storage_addr_t storage_partition_get_addr(storage_partition_t *self, storage_addressing_t out_addressing, storage_addr_t in_addr) {
    if_not_validate_seq(
        self != NULL,
        self->device != NULL,
        in_addr.device == self->device,
        self->size > 0) {
        return STORAGE_ADDR_NULL;
    }

    if (in_addr.addressing == out_addressing) {
        return in_addr;
    }

    storage_addr_t addr;
    addr.device = self->device;
    addr.addressing = out_addressing;

    if (out_addressing == STORAGE_ADDRESSING_ABSOLUTE) {
        addr.ptr = storage_partition_get_abs_addr(self, in_addr.ptr);
    } else {
        addr.ptr = storage_partition_get_rel_addr(self, in_addr.ptr);
    }

    return addr;
}

ptr_t storage_partition_get_abs_addr(storage_partition_t *self, storage_ptr_t rel_addr) {
    if (self->device == NULL) {
        error(CODE_NULL_REF, "storage_partition_get_abs_addr: device is NULL");
        return 0;
    }
    if (self->size == 0) {
        error(CODE_INVALID_STATE, "storage_partition_get_abs_addr: size is 0");
        return 0;
    }

    if ((uint32_t)rel_addr >= self->size) {
        error(CODE_OUT_OF_BOUNDS, "storage_partition_get_abs_addr: rel_addr %p is out of bounds", rel_addr);
        return 0;
    }

    return rel_addr + (uint32_t)self->device->base_addr;
}

ptr_t storage_partition_get_rel_addr(storage_partition_t *self, storage_ptr_t abs_addr) {
    if (self->device == NULL) {
        error(CODE_NULL_REF, "storage_partition_get_rel_addr: device is NULL");
        return 0;
    }
    if (self->size == 0) {
        error(CODE_INVALID_STATE, "storage_partition_get_rel_addr: size is 0");
        return 0;
    }

    if (abs_addr < self->device->base_addr || abs_addr >= self->device->base_addr + self->size) {
        error(CODE_OUT_OF_BOUNDS, "storage_partition_get_rel_addr: abs_addr %p is out of bounds", abs_addr);
        return 0;
    }

    return abs_addr - (uint32_t)self->device->base_addr;
}

storage_addr_t storage_partition_find_addr(storage_partition_t *self, storage_ptr_t addr) {
    if (self->device == NULL) {
        error(CODE_NULL_REF, "storage_partition_find_addr: device is NULL");
        return STORAGE_ADDR_NULL;
    }
    if (self->size == 0) {
        error(CODE_INVALID_STATE, "storage_partition_find_addr: size is 0");
        return STORAGE_ADDR_NULL;
    }

    storage_addr_t result = storage_partition_addr(self, self->bounds.addressing, addr);
    if (!storage_bounds_contains_addr(&self->bounds, result)) {
        // if we don't find the address under the current addressing, try the other one
        // TODO: this may be a bad idea, but based on the stream interface we don't know if the ptr is relative or absolute
        // so we need to try both, or we need to enforce one or the other at a higher level
        result = storage_partition_addr(self, 
            self->bounds.addressing == STORAGE_ADDRESSING_ABSOLUTE ? STORAGE_ADDRESSING_RELATIVE : STORAGE_ADDRESSING_ABSOLUTE, 
            addr);
        if (!storage_bounds_contains_addr(&self->bounds, result)) {
            error(CODE_OUT_OF_BOUNDS, "storage_partition_find_addr: addr %p is out of bounds", addr);
            return STORAGE_ADDR_NULL;
        }
    }

    return result;
}

storage_addr_t storage_partition_get_start_addr(storage_partition_t *self) {
    return storage_bounds_start_addr(&self->bounds);
}

storage_addr_t storage_partition_get_end_addr(storage_partition_t *self) {
    return storage_bounds_end_addr(&self->bounds);
}

mlen_t storage_partition_get_count(storage_partition_t *self, storage_segment_unit_t segment_unit) {
    if (self->device == NULL) {
        error(CODE_NULL_REF, "storage_partition_get_block_count: device is NULL");
        return 0;
    }
    if (self->size == 0) {
        error(CODE_INVALID_STATE, "storage_partition_get_block_count: size is 0");
        return 0;
    }

    return self->size / self->device->segment_sizes[segment_unit].size;
}

index_t storage_partition_get_index(storage_partition_t *self, storage_segment_unit_t segment_unit, ptr_t addr) {
    if (self->device == NULL) {
        error(CODE_NULL_REF, "storage_partition_get_index: device is NULL");
        return INDEX_INVALID;
    }
    if (self->size == 0) {
        error(CODE_INVALID_STATE, "storage_partition_get_index: size is 0");
        return INDEX_INVALID;
    }
    
    return self->index;

    // if (addr < self->device->partitions[0].start_addr) {
    //     addr = (uint32_t)addr + self->device->partitions[0].start_addr;
    // }

    // if (addr >= (self->start_addr + self->size) - self->device->segment_sizes[segment_unit].size) {
    //     error(CODE_OUT_OF_BOUNDS, "storage_partition_get_index: sector address %p is out of bounds", addr);
    //     return INDEX_INVALID;
    // }

    // index_t index = (addr - self->start_addr) / self->device->segment_sizes[segment_unit].size;

    // if (index < 0 || index >= storage_partition_get_count(self, segment_unit)) {
    //     error(CODE_OUT_OF_BOUNDS, "storage_partition_get_index: sector address %p is out of bounds", addr);
    //     return INDEX_INVALID;
    // }

    // return index;
}

/**
 * size in bytes of a unit reported by the interface (min write unit, min erase unit, ...)
 */
static len_t __unit_size(storage_device_t *device, storage_segment_size_t unit) {
    if (unit.unit >= STORAGE_SEGMENT_TYPE_COUNT) {
        return 0;
    }
    return device->segment_sizes[unit.unit].size * unit.size;
}

/**
 * Resolve an address for an operation of `len` bytes on a partition.
 * Checks that the whole range [addr, addr + len) is inside the partition. If `align` is
 * greater than 1 the start (as an offset from the device base) and `len` must both be
 * multiples of it.
 * @param out_addr the same location as an absolute address that carries the partition
 * @param out_offset offset of the location from the start of the partition
 */
static code_t __partition_resolve(storage_partition_t *self, const char *op, storage_addr_t addr, 
    len_t len, len_t align, storage_addr_t *out_addr, len_t *out_offset) {
    if (addr.device == NULL) {
        addr.device = self->device;
    }
    if (addr.device != self->device || (addr.partition != NULL && addr.partition != self)) {
        return error(CODE_INVALID_ARGS, "storage_partition_%s: addr %p does not belong to partition %s", op, addr.ptr, self->name);
    }
    if (len == 0) {
        return error(CODE_INVALID_ARGS, "storage_partition_%s: len is 0", op);
    }

    // partition bounds are always absolute (see storage_partition_init)
    uint32_t abs = (uint32_t)storage_addr_to_abs(&addr);
    uint32_t start = (uint32_t)self->bounds.start;

    if (abs < start || (uint64_t)(abs - start) + len > self->size) {
        return error(CODE_OUT_OF_BOUNDS, "storage_partition_%s: range %p + %u is outside of partition %s", op, (void *)abs, len, self->name);
    }

    if (align > 1) {
        uint32_t device_offset = abs - (uint32_t)self->device->base_addr;
        if (device_offset % align != 0 || len % align != 0) {
            return error(CODE_INVALID_ARGS, "storage_partition_%s: device offset 0x%x and len %u must be multiples of %u", op, device_offset, len, align);
        }
    }

    if (out_addr != NULL) {
        *out_addr = storage_partition_addr_abs(self, (storage_ptr_t)abs);
    }
    if (out_offset != NULL) {
        *out_offset = abs - start;
    }
    return CODE_SUCCESS;
}

// TODO: read_at?
vlen_t storage_partition_read_from(storage_partition_t *self, ptr_t dst_addr, storage_addr_t src_addr, len_t read_len) {
    __VALIDATE_PARTITION_ACTION(self, read, READ)
    if (dst_addr == NULL) {
        return error(CODE_NULL_REF, "storage_partition_read_from: dst_addr is NULL");
    }
    storage_addr_t addr;
    try_fail(__partition_resolve(self, "read", src_addr, read_len, 1, &addr, NULL));
    return self->device->interface->read(self->device->interface, dst_addr, addr, read_len);
}

vlen_t storage_partition_read(storage_partition_t *self, ptr_t dst_addr, len_t offset, len_t len) {
    return storage_partition_read_from(self, dst_addr, storage_partition_addr(self, self->bounds.addressing, self->bounds.start + offset), len);
}

vlen_t storage_partition_program(storage_partition_t *self, storage_addr_t dst_addr, ptr_t src_addr, len_t len) {
    __VALIDATE_PARTITION_ACTION(self, write, WRITE)
    if (src_addr == NULL) {
        return error(CODE_NULL_REF, "storage_partition_program: src_addr is NULL");
    }
    len_t unit = __unit_size(self->device, storage_interface_min_write_unit(self->device->interface));
    if (unit == 0) {
        return error(CODE_INVALID_STATE, "storage_partition_program: device %s has no write unit", self->device->name);
    }
    storage_addr_t addr;
    try_fail(__partition_resolve(self, "program", dst_addr, len, unit, &addr, NULL));
    return self->device->interface->write(self->device->interface, addr, src_addr, len);
}

vlen_t storage_partition_erase(storage_partition_t *self, storage_addr_t start, len_t len) {
    __VALIDATE_PARTITION_ACTION(self, erase, ERASE)
    len_t unit = __unit_size(self->device, storage_interface_min_erase_unit(self->device->interface));
    if (unit == 0) {
        return error(CODE_INVALID_STATE, "storage_partition_erase: device %s has no erase unit", self->device->name);
    }
    storage_addr_t addr;
    try_fail(__partition_resolve(self, "erase", start, len, unit, &addr, NULL));
    return self->device->interface->erase(self->device->interface, addr, len);
}

/**
 * read-modify-erase-write of one erase unit of a flash partition. `buf` is a scratch
 * buffer of one erase unit. `unit_offset` is the offset of the erase unit from the start
 * of the partition, `in_unit` the offset of the new data inside the unit.
 */
static code_t __flash_update_unit(storage_partition_t *self, uint8_t *buf, len_t unit_offset, 
    len_t erase_size, len_t prog_size, len_t in_unit, const uint8_t *src, len_t len) {
    storage_addr_t unit_addr = storage_partition_addr_rel(self, (storage_ptr_t)unit_offset);

    vlen_t done = storage_partition_read_from(self, buf, unit_addr, erase_size);
    if (done != erase_size) {
        return error(done < 0 ? (code_t)done : CODE_IO_ERROR, "storage_partition_write_at: failed to read back unit at offset 0x%x", unit_offset);
    }

    // programming can only clear bits. an erase is needed if any bit has to go from 0 to 1.
    bool changed = false;
    bool need_erase = false;
    for (len_t i = 0; i < len; i++) {
        uint8_t old = buf[in_unit + i];
        if (old != src[i]) {
            changed = true;
            if ((src[i] & ~old) != 0) {
                need_erase = true;
                break;
            }
        }
    }

    if (!changed) {
        return CODE_NO_CHANGE;
    }

    // a NAND page can't be programmed twice between erases
    if (self->device->device_type != STORAGE_DEVICE_TYPE_FLASH_NOR) {
        need_erase = true;
    }

    memcpy(buf + in_unit, src, len);

    len_t prog_start = 0;
    len_t prog_len = erase_size;

    if (need_erase) {
        done = storage_partition_erase(self, unit_addr, erase_size);
        if (done != erase_size) {
            return error(done < 0 ? (code_t)done : CODE_IO_ERROR, "storage_partition_write_at: failed to erase unit at offset 0x%x", unit_offset);
        }
    } else {
        // only the pages that hold new data need to be programmed
        prog_start = (in_unit / prog_size) * prog_size;
        prog_len = (((in_unit + len + prog_size - 1) / prog_size) * prog_size) - prog_start;
    }

    done = storage_partition_program(self, storage_addr_offset(&unit_addr, prog_start), buf + prog_start, prog_len);
    if (done != prog_len) {
        // if this follows an erase the old content of the unit is lost here. see the note on
        // power loss in storage.h.
        return error(done < 0 ? (code_t)done : CODE_IO_ERROR, "storage_partition_write_at: failed to program unit at offset 0x%x%s", unit_offset, need_erase ? " after erasing it" : "");
    }

    return CODE_SUCCESS;
}

// TODO: write_to?
vlen_t storage_partition_write_at(storage_partition_t *self, storage_addr_t dst_addr, ptr_t src_addr, len_t len) {
    __VALIDATE_PARTITION_ACTION(self, write, WRITE)
    if (src_addr == NULL) {
        return error(CODE_NULL_REF, "storage_partition_write_at: src_addr is NULL");
    }

    storage_addr_t addr;
    len_t offset;
    try_fail(__partition_resolve(self, "write_at", dst_addr, len, 1, &addr, &offset));

    if (!storage_device_is_flash(self->device)) {
        return self->device->interface->write(self->device->interface, addr, src_addr, len);
    }

    // flash can only be programmed in whole pages and only clears bits. bits are set again
    // by erasing a whole erase unit. so each erase unit the write touches is read into ram,
    // changed there, erased if needed and programmed back.
    len_t erase_size = __unit_size(self->device, storage_interface_min_erase_unit(self->device->interface));
    len_t prog_size = __unit_size(self->device, storage_interface_min_write_unit(self->device->interface));
    if (erase_size == 0 || prog_size == 0 || erase_size % prog_size != 0) {
        return error(CODE_INVALID_STATE, "storage_partition_write_at: device %s has invalid erase unit %u or write unit %u", self->device->name, erase_size, prog_size);
    }
    // the erase units are counted from the device base, the partition must start on one
    if (((uint32_t)self->bounds.start - (uint32_t)self->device->base_addr) % erase_size != 0) {
        return error(CODE_INVALID_STATE, "storage_partition_write_at: partition %s does not start on an erase unit", self->name);
    }

    uint8_t *buf = MALLOC(erase_size);
    if (buf == NULL) {
        return error(CODE_ALLOC_FAIL, "storage_partition_write_at: failed to allocate %u bytes", erase_size);
    }

    const uint8_t *src = src_addr;
    len_t written = 0;
    code_t result = CODE_SUCCESS;

    while (written < len) {
        len_t unit_offset = ((offset + written) / erase_size) * erase_size;
        len_t in_unit = (offset + written) - unit_offset;
        len_t count = len - written;
        if (count > erase_size - in_unit) {
            count = erase_size - in_unit;
        }

        result = __flash_update_unit(self, buf, unit_offset, erase_size, prog_size, in_unit, src + written, count);
        if (IS_FAILURE(result)) {
            break;
        }
        written += count;
    }

    FREE(buf);

    if (IS_FAILURE(result)) {
        return result;
    }
    return written;
}

vlen_t storage_partition_write(storage_partition_t *self, len_t offset, ptr_t src_addr, len_t len) {
    return storage_partition_write_at(self, storage_partition_addr(self, self->bounds.addressing, self->bounds.start + offset), src_addr, len);
}

vlen_t storage_partition_write_pattern_at(storage_partition_t *self, storage_addr_t dst_addr, ptr_t src_addr, len_t write_len, len_t pattern_len) {
    __VALIDATE_PARTITION_ACTION(self, write, WRITE)
    divmodu32_result_t divmod = divmodu32(write_len, pattern_len);
    len_t total = 0;
    vlen_t written = 0;

    for (len_t i = 0; i < divmod.quotient; i++) {
        written = storage_partition_write_at(self, storage_addr_offset(&dst_addr, total), src_addr, pattern_len);

        if (written < 0) {
            return error((code_t)written, "storage_partition_write_pattern_at: write failed");
        } else {
            total += written;
        }
    }

    if (divmod.remainder > 0) {
        written = storage_partition_write_at(self, storage_addr_offset(&dst_addr, total), src_addr, divmod.remainder);

        if (written < 0) {
            return error((code_t)written, "storage_partition_write_pattern_at: write failed");
        } else {
            total += written;
        }
    }

    return total;
}

vlen_t storage_partition_write_pattern(storage_partition_t *self, len_t offset, ptr_t src_addr, len_t write_len, len_t pattern_len) {
    return storage_partition_write_pattern_at(self, storage_partition_addr(self, self->bounds.addressing, self->bounds.start + offset), src_addr, write_len, pattern_len);
}

vlen_t storage_partition_set(storage_partition_t *self, storage_addr_t dst_addr, len_t write_len, char c) {
    __VALIDATE_PARTITION_ACTION(self, write, WRITE)
    return storage_partition_write_pattern_at(self, dst_addr, (storage_ptr_t)&c, write_len, 1);
}

bool storage_partition_has_permission(storage_partition_t *self, storage_partition_action_t permission) {
    if (self == NULL) {
        return false;
    }
    return has_all_flags(self->permissions, permission);
}

code_t storage_partition_sync(storage_partition_t *self) {
    validate_not_null(self, self->device, self->device->interface);
    __VALIDATE_PARTITION_ACTION(self, sync, SYNC);

    if (self->device->interface->sync != NULL) {
        return self->device->interface->sync(self->device->interface);
    }
    return CODE_UNHANDLED;
}



/********* STORAGE_DEVICE *********/
code_t storage_device_init(storage_device_t *self, const char *name, uint64_t id, inst_num_t inst_num, 
    storage_ptr_t base_addr, storage_interface_t *iface, storage_device_type_t device_type, 
    storage_partition_t *partitions, slen_t partition_count, storage_segment_size_t segment_sizes[STORAGE_SEGMENT_TYPE_COUNT], 
    storage_segment_unit_t primary_segment_unit, storage_device_action_t permissions) {
    validate(self != NULL);
    validate(iface != NULL);

    self->name = name ? name : "NON";
    self->id = id;
    self->inst_num = inst_num;
    self->impl = NULL;
    self->base_addr = base_addr;
    self->interface = iface;
    self->partition_count = partition_count;
    self->device_type = device_type;
    self->partitions = partitions;
    self->primary_segment_unit = primary_segment_unit;
    self->permissions = permissions;
    storage_device_bounds_init(&self->bounds, self, STORAGE_ADDRESSING_ABSOLUTE, base_addr, base_addr + segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size);

    for (int i = 0; i < STORAGE_SEGMENT_TYPE_COUNT; i++) {
        self->segment_sizes[i] = segment_sizes[i];

        if (self->segment_sizes[i].size == 0) {
            error(CODE_INVALID_ARGS, "storage_device_init: segment size %i is 0", i);
            return CODE_INVALID_ARGS;
        }
    }

    divmodu32_result_t divmod = divmodu32(self->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size,
        self->segment_sizes[self->primary_segment_unit].size);

    if (divmod.remainder != 0) {
        error(CODE_INVALID_ARGS, "storage_device_init: segment size %i is not a multiple of primary segment size %i", 
            self->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size, self->segment_sizes[self->primary_segment_unit].size);
        return CODE_INVALID_ARGS;
    }

    self->primary_segment_count = divmod.quotient;

    code_t result = CODE_SUCCESS;

    for (int i = STORAGE_SEGMENT_TYPE_COUNT; i > 0; i--) {
        if (self->segment_sizes[i].size == 0) {
            error(CODE_INVALID_ARGS, "storage_device_init: segment size %i is 0", i);
            return CODE_INVALID_ARGS;
        }
        if (self->segment_sizes[i - 1].size % self->segment_sizes[i].size != 0) {
            error(CODE_INVALID_ARGS, "storage_device_init: segment size %i is not a multiple of segment size %i", 
                self->segment_sizes[i - 1].size, self->segment_sizes[i].size);
            return CODE_INVALID_ARGS;
        }
    }

    if (self->partition_count == 0) {
        return error(CODE_INVALID_STATE, "storage_device_init: partition count is 0");
    } else {
        // validate partitions
        for (mlen_t i = 0; i < self->partition_count; i++) {
            storage_partition_t *partition = &self->partitions[i];

            result = __storage_partition_validate(partition);
        }
    }

    if (result != CODE_SUCCESS) {
        return CODE_PARTIAL_SUCCESS;
    }
    
    return CODE_SUCCESS;
}

code_t storage_device_validate_addr(storage_device_t *device, storage_addr_t *addr) {
    validate_seq(
        device != NULL,
        device->base_addr != NULL,
        device->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size > 0,
        addr->device == device
    );

    if (addr->addressing == STORAGE_ADDRESSING_ABSOLUTE) {
        if (addr->ptr < device->base_addr || addr->ptr >= device->base_addr + device->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size) {
            return error(CODE_OUT_OF_BOUNDS, "storage_device_validate_addr: addr %p is out of bounds", addr->ptr);
        }
    } else if (addr->addressing == STORAGE_ADDRESSING_RELATIVE) {
        if ((uint32_t)addr->ptr >= device->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size) {
            return error(CODE_OUT_OF_BOUNDS, "storage_device_validate_addr: addr %p is out of bounds", addr->ptr);
        }
    } else {
        return error(CODE_INVALID_STATE, "storage_device_validate_addr: invalid addressing %d", addr->addressing);
    }
    return CODE_SUCCESS;
}

storage_ptr_t storage_device_get_rel_addr(storage_device_t *self, storage_ptr_t abs_addr) {
    if (self->base_addr == NULL) {
        error(CODE_NULL_REF, "storage_device_get_rel_addr: base_addr is NULL");
        return 0;
    }
    if ((uint32_t)abs_addr < (uint32_t)self->base_addr || (uint32_t)abs_addr >= (uint32_t)self->base_addr + self->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size) {
        error(CODE_OUT_OF_BOUNDS, "storage_device_get_rel_addr: abs_addr %p is out of bounds", abs_addr);
        return 0;
    }

    return abs_addr - (uint32_t)self->base_addr;
}

storage_ptr_t storage_device_get_abs_addr(storage_device_t *self, storage_ptr_t rel_addr) {
    if (self->base_addr == STORAGE_PTR_NULL) {
        error(CODE_NULL_REF, "storage_device_get_abs_addr: base_addr is NULL");
        return 0;
    }
    if ((uint32_t)rel_addr >= self->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size) {
        error(CODE_OUT_OF_BOUNDS, "storage_device_get_abs_addr: rel_addr %p is out of bounds", rel_addr);
        return 0;
    }

    return rel_addr + (uint32_t)self->base_addr;
}

index_t storage_device_get_offset_at(storage_device_t *self, storage_addr_t *addr) {
    if_not_validate_seq(
        self != NULL,
        self->base_addr != NULL,
        self->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size > 0) {
        return INDEX_INVALID;
    }

    storage_addr_t start_addr = storage_device_addr_abs(self, self->base_addr);
    int64_t offset = storage_addr_compare(&start_addr, addr);

    if (offset < 0) {
        error(CODE_OUT_OF_BOUNDS, "storage_device_get_offset_at: addr %p is before start %p", addr->ptr, start_addr.ptr);
        return INDEX_INVALID;
    } else if (offset >= self->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size) {
        error(CODE_OUT_OF_BOUNDS, "storage_device_get_offset_at: addr %p is after end %p", addr->ptr, start_addr.ptr + self->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size);
        return INDEX_INVALID;
    }

    return offset;
}

storage_addr_t storage_device_get_addr(storage_device_t *self, storage_addressing_t out_addressing, storage_addr_t in_addr) {
    if_not_validate_seq(
        self != NULL,
        self->base_addr != NULL,
        self->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size > 0) {
        error(CODE_UNINITIALIZED, "storage_device_get_addr: device is not initialized");
        return STORAGE_ADDR_NULL;
    }

    if (in_addr.addressing == out_addressing) {
        return in_addr;
    }

    // the result is a device address: absolute, or relative to the device base
    if (in_addr.device == NULL) {
        in_addr.device = self;
    }
    storage_addr_t addr;
    addr.device = self;
    addr.partition = NULL;
    addr.addressing = out_addressing;
    addr.ptr = storage_addr_to_abs(&in_addr);

    if (out_addressing == STORAGE_ADDRESSING_RELATIVE) {
        addr.ptr = storage_device_get_rel_addr(self, addr.ptr);
    }

    return addr;
}

storage_ptr_t storage_device_get_start_addr(storage_device_t *self) {
    if_not_validate_seq(
        self != NULL,
        self->partitions != NULL,
        self->primary_segment_count > 0,
        storage_bounds_validate(&self->partitions[0].bounds, true),
        self->partitions[0].bounds.start == NULL || self->partitions[0].bounds.start == self->base_addr) {
        error(CODE_UNINITIALIZED, "storage_device_get_start_addr: device is not initialized");
        return NULL;
    }

    return self->base_addr;
}

len_t storage_device_get_size(storage_device_t *self) {
    len_t size1 = 0;
    for (int i = 0; i < self->partition_count; i++) {
        size1 += self->partitions[i].size;
    }
    len_t size2 = self->primary_segment_count * self->segment_sizes[self->primary_segment_unit].size;
    if (size1 != size2) {
        error(CODE_INVALID_STATE, "storage_device_get_size: calculated size %i does not match expected size %i", size1, size2);
    }
    return size1;
}

code_t storage_device_get_partition_at(storage_device_t *self, storage_addr_t addr, storage_partition_t **out_partition) {
    validate_seq(
        self != NULL,
        self->base_addr != NULL,
        self->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size > 0,
        self->partitions != NULL,
        self->partition_count > 0,
        out_partition != NULL);
    
    if (addr.partition != NULL) {
        if (addr.partition->device != self) {
            error(CODE_INVALID_STATE, "storage_device_get_partition_at: addr %p is not in device %s", addr.ptr, self->name);
            return CODE_INVALID_STATE;
        }
        // TODO: do we need to verify that the partition is valid or assume if it made it here it has been properly attached?
        *out_partition = addr.partition;
        return CODE_SUCCESS;
    }

    storage_addr_t rel_addr = storage_device_get_addr(self, STORAGE_ADDRESSING_RELATIVE, addr);
    validate(!storage_addr_is_null(&rel_addr));
    storage_addr_t partition_addr;

    for (int i = 0; i < self->partition_count; i++) {
        if (storage_bounds_contains_addr(&self->partitions[i].bounds, rel_addr)) {
            *out_partition = &self->partitions[i];
            return CODE_SUCCESS;
        }
    }
    return CODE_NOT_FOUND;
}

code_t storage_device_get_partition(storage_device_t *self, storage_addr_t addr, len_t offset, storage_partition_t **out_partition) {
    return storage_device_get_partition_at(self, storage_addr_offset(&addr, offset), out_partition);
}

code_t storage_device_get_partition_from(storage_device_t *self, len_t offset, storage_partition_t **out_partition, storage_addr_t *out_partition_addr) {
    for (int i = 0; i < self->partition_count; i++) {
        storage_partition_t *partition = &self->partitions[i];
        if (partition->size >= offset) {
            if (out_partition != NULL) {
                *out_partition = partition;
            }
            if (out_partition_addr != NULL) {
                *out_partition_addr = storage_bounds_get_addr_from(&partition->bounds, offset);
            }
            return CODE_SUCCESS;
        } else {
            offset -= partition->size;
        }
    }
    return CODE_OUT_OF_BOUNDS;
}





/********* STORAGE_STREAM *********/
#define STORAGE_STREAM_WRITE_PTR(_stream) (_stream)->input
#define STORAGE_STREAM_WRITE_ADDR(_self) storage_addr(_self->device, _self->partition, _self->bounds.addressing, STORAGE_STREAM_WRITE_PTR(&_self->base))
#define STORAGE_STREAM_READ_PTR(_stream) (_stream)->output
#define STORAGE_STREAM_READ_ADDR(_self) storage_addr(_self->device, _self->partition, _self->bounds.addressing, STORAGE_STREAM_READ_PTR(&_self->base))

static bool __storage_stream_can_read(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    return has_flags(self->partition->permissions, STORAGE_PARTITION_ACTION_READ);
}

static bool __storage_stream_can_write(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    return has_flags(self->partition->permissions, STORAGE_PARTITION_ACTION_WRITE);
}

static bool __storage_stream_can_seek(stream_t *stream, stream_channel_t ch) {
    storage_stream_t *self = stream->impl;
    return has_flags(self->partition->device->permissions, STORAGE_DEVICE_ACTION_SEEK);
}

static bool __storage_stream_can_flush(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    return has_flags(self->partition->device->permissions, STORAGE_DEVICE_ACTION_FLUSH);
}

static code_t __storage_stream_dispose(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    self->current_addr = STORAGE_ADDR_NULL;
    self->partition = NULL;
    // self->stream_len = 0;
    self->bounds = STORAGE_BOUNDS_NULL;

    stream->impl = NULL;
    stream->can_read = NULL;
    stream->can_write = NULL;
    stream->can_seek = NULL;
    stream->can_flush = NULL;
    stream->dispose = NULL;

    return CODE_SUCCESS;
}

static storage_addr_t __storage_stream_get_addr(stream_t *stream, stream_channel_t ch) {
    storage_stream_t *self = stream->impl;
    storage_partition_t *partition = self->partition;
    storage_ptr_t ptr = NULL;

    if (ch == STREAM_CHANNEL_WRITE) {
        ptr = STORAGE_STREAM_WRITE_PTR(stream);
    } else if (ch == STREAM_CHANNEL_READ) {
        ptr = STORAGE_STREAM_READ_PTR(stream);
    } else {
        error(CODE_INVALID_ARGS, "__storage_stream_get_addr: invalid channel %i. must specify read or write.", ch);
        return STORAGE_ADDR_NULL;
    }

    if (self->partition != NULL) {
        return storage_partition_get_addr(self->partition, self->bounds.addressing, 
            storage_addr(partition->device, self->partition, self->bounds.addressing, ptr));
    } else {
        return storage_device_get_addr(self->device, self->bounds.addressing, storage_addr(self->device, self->partition, self->bounds.addressing, ptr));
    }
}

static code_t __storage_stream_flush(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    if (!stream->can_flush(stream)) {
        return CODE_ACCESS_DENIED;
    }

    return CODE_UNIMPLEMENTED;
}

static vlen_t __storage_stream_get_len(stream_t *stream, stream_channel_t ch) {
    storage_stream_t *self = stream->impl;

    if (ch == STREAM_CHANNEL_NONE) {
        return error(CODE_INVALID_ARGS, "__storage_stream_get_len: invalid channel %i", ch);
    }

    return storage_bounds_get_len(&self->bounds);
}

static index_t __storage_stream_get_pos(stream_t *stream, stream_channel_t ch) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->partition->device;
    storage_partition_t *block;
    storage_addr_t addr = STORAGE_ADDR_NULL;

    if (ch == STREAM_CHANNEL_WRITE) {
        addr = STORAGE_STREAM_WRITE_ADDR(self);
    } else if (ch == STREAM_CHANNEL_READ) {
        addr = STORAGE_STREAM_READ_ADDR(self);
    } else if (ch == STREAM_CHANNEL_ALL) {
        if (stream->input == stream->output) {
            addr = STORAGE_STREAM_WRITE_ADDR(self);
        } else {
            error(CODE_INVALID_STATE, "__storage_stream_get_pos: request for STREAM_CHANNEL_ALL but input and output are not the same");
            return -1;
        }
    } else if (ch == STREAM_CHANNEL_ANY) {
        if (stream->input == stream->output) {
            if (STORAGE_STREAM_WRITE_PTR(stream) != NULL) {
                addr = STORAGE_STREAM_WRITE_ADDR(self);
            } else if (STORAGE_STREAM_READ_PTR(stream) != NULL) {
                addr = STORAGE_STREAM_READ_ADDR(self);
            }
        } else {
            error(CODE_INVALID_STATE, "__storage_stream_get_pos: request for STREAM_CHANNEL_ANY but input and output are not the same");
            return -1;
        }
    } else {
        error(CODE_INVALID_ARGS, "__storage_stream_get_pos: invalid channel %i", ch);
        return -1;
    }

    if (!storage_addr_is_valid(&addr)) {
        error(CODE_INVALID_STATE, "__storage_stream_get_pos: addr is not valid: %p", addr.ptr);
        return -1;
    }

    if (self->partition != NULL) {
        if_not_try(storage_partition_validate_addr(self->partition, &addr, 0, 0)) {
            error(CODE_INVALID_STATE, "__storage_stream_get_pos: partition addr %p is not valid", addr);
            return INDEX_INVALID;
        }

        return storage_bounds_get_offset_at(&self->partition->bounds, &addr);
    } else {
        if_not_try(storage_device_validate_addr(storage, &addr)) {
            error(CODE_INVALID_STATE, "__storage_stream_get_pos: device addr %p is not valid", addr);
            return -1;
        }

        return storage_device_get_offset_at(storage, &addr);
    }
}

static vlen_t __storage_stream_get_size(stream_t *stream, stream_channel_t ch) {
    storage_stream_t *self = stream->impl;
    if (self->partition != NULL) {
        return self->partition->size;
    } else if (self->device != NULL) {
        return self->device->segment_sizes[STORAGE_SEGMENT_TYPE_DEVICE].size;
    } else {
        return error(CODE_INVALID_STATE, "__storage_stream_get_size: device is NULL");
    }
}

static vlen_t __storage_stream_read(stream_t *stream, ptr_t dst_addr, len_t read_len) {
    storage_stream_t *self = stream->impl;
    storage_partition_t *partition = self->partition;

    if (stream->output == NULL) {
        return error(CODE_NULL_REF, "__storage_stream_read: stream->output is NULL");
    }

    storage_addr_t addr = __storage_stream_get_addr(stream, STREAM_CHANNEL_READ);
    
    if (!storage_addr_is_valid(&addr)) {
        return error(CODE_INVALID_STATE, "__storage_stream_read: addr is not valid: %p", addr.ptr);
    }

    if (partition == NULL) {
        try_fail(storage_device_get_partition_at(self->device, addr, &partition));
    }

    if (partition == NULL) {
        return error(CODE_INVALID_STATE, "__storage_stream_read: failed to find partition for addr: %p", addr.ptr);
    }

    len_t read = storage_partition_read_from(partition, dst_addr, addr, read_len);
    STORAGE_STREAM_READ_PTR(stream) += read;

    if (read != read_len) {
        error(CODE_IO_ERROR, "__storage_stream_read: requested read_len %i, got result %i", read_len, read);
    }

    return read;
}

static code_t __storage_stream_write(stream_t *stream, ptr_t src_addr, len_t write_len) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    storage_partition_t *partition = self->partition;

    storage_addr_t addr = __storage_stream_get_addr(stream, STREAM_CHANNEL_WRITE);
    if (!storage_addr_is_valid(&addr)) {
        return error(CODE_INVALID_STATE, "__storage_stream_write: addr is not valid: %p", addr.ptr);
    }

    if (partition == NULL) {
        storage_device_get_partition_at(self->device, addr, &partition);
    }

    if (partition == NULL) {
        error(CODE_INVALID_STATE, "__storage_stream_read: failed to find partition for addr: %p", addr.ptr);
        return 0;
    }

    len_t written = storage_partition_write_at(partition, addr, src_addr, write_len);
    STORAGE_STREAM_WRITE_PTR(stream) += written;

    if (written == write_len) {
        return CODE_SUCCESS;
    } else {
        error(CODE_IO_ERROR, "__storage_stream_write: requested write_len %i, got result %i", write_len, written);
        return written;
    }
}

static code_t __storage_stream_write_byte(stream_t *stream, ptr_t src_addr) {
    return __storage_stream_write(stream, src_addr, 1);
}

static code_t __storage_stream_seek(stream_t *stream, stream_channel_t ch, len_t pos, void **out_ptr) {
    validate_seq(
        stream != NULL,
        stream->impl != NULL
    );
    
    storage_stream_t *self = stream->impl;
    storage_partition_t *partition = self->partition;

    validatec(self->device != NULL, CODE_NULL_REF);
    validatec(has_flags(partition->device->permissions, STORAGE_DEVICE_ACTION_SEEK), CODE_ACCESS_DENIED);

    storage_addr_t addr = __storage_stream_get_addr(stream, ch);

    if (partition == NULL) {
        storage_device_get_partition_at(self->device, addr, &partition);
        if (partition == NULL) {
            error(CODE_INVALID_STATE, "__storage_stream_seek: failed to find partition for addr: %p", addr.ptr);
            return CODE_NOT_FOUND;
        }

        addr = storage_partition_get_addr(partition, partition->bounds.addressing, 
            storage_addr(self->device, partition, partition->bounds.addressing, partition->bounds.start + pos));
        
        try_fail(storage_addr_validate(&addr));
    } else {
        try_fail(storage_device_validate_addr(partition->device, &addr));

    }
        
    if (ch == STREAM_CHANNEL_WRITE) {
        stream->input = addr.ptr;
    } else if (ch == STREAM_CHANNEL_READ) {
        stream->output = addr.ptr;
    } else if (ch == STREAM_CHANNEL_ALL || ch == STREAM_CHANNEL_ANY) {
        stream->input = addr.ptr;
        stream->output = addr.ptr;
    } else {
        return CODE_INVALID_ARGS;
    }

    if (out_ptr != NULL) {
        *out_ptr = addr.ptr;
    }
    
    return CODE_SUCCESS;
}

code_t storage_partition_stream_init(storage_stream_t *store_stream, storage_partition_t *partition,
    len_t offset, len_t stream_len) {
    validate_seq(
        store_stream != NULL,
        partition != NULL
    );

    store_stream->partition = partition;
    storage_partition_bounds_init(&store_stream->bounds, partition, partition->bounds.addressing, partition->bounds.start + offset, partition->bounds.start + offset + stream_len); 
    try_fail(storage_bounds_validate(&store_stream->bounds, false));
    
    if (stream_len > 0) {
        if (storage_bounds_get_len(&store_stream->bounds) < stream_len) {
            return error(CODE_OUT_OF_BOUNDS, "storage_device_stream_init: stream bounds size %i is less than stream_len %i", store_stream->partition->size, stream_len);
        }

        if (((long)partition->size - offset) < stream_len) {
            return error(CODE_OUT_OF_BOUNDS, "storage_device_stream_init: partition size %i is less than stream_len %i", store_stream->partition->size, stream_len);
        }
    }

    // storage_addr_t partition_addr = storage_partition_get_addr(store_stream->partition, STORAGE_ADDRESSING_RELATIVE, start_addr);
    // if (partition_addr.ptr < partition->start_addr || partition_addr.ptr >= store_stream->partition->start_addr + store_stream->partition->size) {
    //     return error(CODE_OUT_OF_BOUNDS, "storage_device_stream_init: addr %p is out of bounds", start_addr.ptr);
    // }
    
    stream_t *stream = &store_stream->base;
    stream_init(stream, NULL);
    

    // start_addr = storage_partition_get_addr(partition, STORAGE_ADDRESSING_RELATIVE, start_addr);
    // storage_addr_t end_addr = storage_addr_offset(start_addr, stream_len);
    // try_fail(storage_partition_validate_addr(partition, partition->device->primary_segment_count, end_addr, 0, 0));

    stream->impl = store_stream;
    stream->can_read = __storage_stream_can_read;
    stream->can_write = __storage_stream_can_write;
    stream->can_seek = __storage_stream_can_seek;
    stream->can_flush = __storage_stream_can_flush;
    stream->dispose = __storage_stream_dispose;
    stream->flush = __storage_stream_flush;
    stream->get_len = __storage_stream_get_len;
    stream->get_pos = __storage_stream_get_pos;
    stream->get_size = __storage_stream_get_size;
    // input will be the WRITE address (input TO the storage device)
    stream->input = partition->bounds.start;
    // output will be the READ address (output FROM the storage device)
    stream->output = partition->bounds.start;
    stream->read = __storage_stream_read;
    stream->write = __storage_stream_write;
    stream->write_byte = __storage_stream_write_byte;
    stream->seek = __storage_stream_seek;
    // use default stream behavior for the rest
    stream->read_to_end = NULL;
    stream->set_pos = NULL;
    
    
    stream->state = STREAM_STATE_INITIALIZED;

    return CODE_SUCCESS;
}

// code_t storage_device_stream_init(storage_stream_t *store_stream, storage_device_t *device,
//     storage_addr_t start_addr, len_t offset, len_t stream_len) {

//     validate_seq(
//         store_stream != NULL,
//         device != NULL,
//         start_addr.ptr != NULL,
//         stream_len > 0
//     );

//     try_fail(storage_device_get_partition_at(device, start_addr, &store_stream->partition));
//     if (store_stream->partition == NULL) {
//         return error(CODE_OUT_OF_BOUNDS, "storage_device_stream_init: partition not found for addr %p", start_addr.ptr);
//     }

//     if (store_stream->partition->size < stream_len) {
//         return error(CODE_OUT_OF_BOUNDS, "storage_device_stream_init: partition size %i is less than stream_len %i", store_stream->partition->size, stream_len);
//     }

//     storage_addr_t partition_addr = storage_partition_get_addr(store_stream->partition, STORAGE_ADDRESSING_RELATIVE, start_addr);
//     if (partition_addr.ptr < store_stream->partition->start_addr || partition_addr.ptr >= store_stream->partition->start_addr + store_stream->partition->size) {
//         return error(CODE_OUT_OF_BOUNDS, "storage_device_stream_init: addr %p is out of bounds", start_addr.ptr);
//     }
    
//     stream_t *stream = &store_stream->base;
//     stream_init(stream, NULL);

//     store_stream->current_addr = start_addr;
//     store_stream->stream_len = stream_len > 0 ? stream_len : store_stream->partition->size - (uint32_t)start_addr.ptr;
    
//     stream->impl = store_stream;
//     stream->can_read = __storage_stream_can_read;
//     stream->can_write = __storage_stream_can_write;
//     stream->can_seek = __storage_stream_can_seek;
//     stream->can_flush = __storage_stream_can_flush;
//     stream->dispose = __storage_stream_dispose;
//     stream->flush = __storage_stream_flush;
//     stream->get_len = __storage_stream_get_len;
//     stream->get_pos = __storage_stream_get_pos;
//     stream->get_size = __storage_stream_get_size;
//     // input will be the WRITE address (input TO the storage device)
//     stream->input = start_addr.ptr;
//     // output will be the READ address (output FROM the storage device)
//     stream->output = start_addr;
//     stream->read = __storage_stream_read;
//     stream->write = __storage_stream_write;
//     stream->write_byte = __storage_stream_write_byte;
//     stream->seek = __storage_stream_seek;
//     // use default stream behavior for the rest
//     stream->read_to_end = NULL;
//     stream->set_pos = NULL;
    
    
//     stream->state = STREAM_STATE_INITIALIZED;
// }

bool storage_device_type_is_flash(storage_device_type_t device_type) {
    return device_type == STORAGE_DEVICE_TYPE_FLASH_NAND || device_type == STORAGE_DEVICE_TYPE_FLASH_NOR;
}

bool storage_device_is_flash(storage_device_t *device) {
    if (device == NULL) {
        return false;
    }
    return storage_device_type_is_flash(device->device_type);
}

storage_segment_size_t storage_interface_min_write_unit(storage_interface_t *self) {
    if (self == NULL) {
        return (storage_segment_size_t){0, 0};
    }
    if (self->min_write_unit != NULL) {
        return self->min_write_unit(self);
    } else {
        if (storage_device_is_flash(self->device)) {
            return (storage_segment_size_t){ .unit = STORAGE_SEGMENT_TYPE_PAGE, .size = 1 };
        } else {
            return (storage_segment_size_t){ .unit = STORAGE_SEGMENT_TYPE_BYTE, .size = 1 };
        }
    }
}

storage_segment_size_t storage_interface_min_erase_unit(storage_interface_t *self) {
    if (self == NULL) {
        return (storage_segment_size_t){0, 0};
    }
    if (self->min_erase_unit != NULL) {
        return self->min_erase_unit(self);
    } else {
        if (storage_device_is_flash(self->device)) {
            return (storage_segment_size_t){ .unit = STORAGE_SEGMENT_TYPE_SECTOR, .size = 1 };
        } else {
            return (storage_segment_size_t){ .unit = STORAGE_SEGMENT_TYPE_BYTE, .size = 1 };
        }
    }
}

storage_segment_size_t storage_interface_max_erase_unit(storage_interface_t *self) {
    if (self == NULL) {
        return (storage_segment_size_t){0, 0};
    }
    if (self->max_erase_unit != NULL) {
        return self->max_erase_unit(self);
    } else {
        if (storage_device_is_flash(self->device)) {
            return (storage_segment_size_t){ .unit = STORAGE_SEGMENT_TYPE_BLOCK, .size = 1 };
        } else {
            return (storage_segment_size_t){ .unit = STORAGE_SEGMENT_TYPE_BYTE, .size = 1 };
        }
    }
}


// static vlen_t __storage_partition_stream_read(stream_t *stream, void *pdata, len_t size) {

// }

// #define __set_flag(_part_flag, _stream_flag) has_all_flags(partition->permissions, _part_flag) ? (_stream_flag) : 0

// code_t storage_partition_stream_init(stream_t *stream, storage_partition_t *partition, stream_config_t *cfg) {
//     validate_not_null(stream, partition);

//     if (cfg == NULL) {
//         cfg = &STREAM_CONFIG();
//     }

//     if (cfg->owner == NULL) {
//         cfg->owner = partition;
//     }
//     cfg->caps = __set_flag(STORAGE_PARTITION_ACTION_READ, STREAM_CAPS_READ) |
//                 __set_flag(STORAGE_PARTITION_ACTION_READWRITE, STREAM_CAPS_SEEK) |
//                 __set_flag(STORAGE_PARTITION_ACTION_WRITE, STREAM_CAPS_WRITE) |
//                 __set_flag(STORAGE_PARTITION_ACTION_ERASE, STREAM_CAPS_ERASE);
//     cfg->auto_expand = false;
//     cfg->read_behavior = STREAM_BEHAVIOR_ALL_OR_NOTHING;
//     cfg->write_behavior = STREAM_BEHAVIOR_ALL_OR_NOTHING;
//     cfg->resizeable = false;
//     cfg->stream_type = STREAM_TYPE_STORAGE;
    
//     try_fail(stream_init(stream, cfg));

//     stream->impl = partition;
//     stream->read = __storage_partition_stream_read;
    
//     return CODE_SUCCESS;
// }


#endif