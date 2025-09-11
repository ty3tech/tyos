#include "t3/hal/claims.h"
#include "t3/math.h"
#include "t3/core/mem.h"



//**** HW_CLAIM FUNCTIONS ****//
static byte_t __get_mask_byte(hw_claims_t *self, divmodu32_result_t *divmod) {
    return ((byte_t *)self->mask)[divmod->quotient];
}

bool hw_claims_try(hw_claims_t *self, inst_num_t inst_num, bool claim) {
    if (claim && hw_claims_is_claimed(self, inst_num)) {
        return false;
    } else if (!claim && hw_claims_is_available(self, inst_num)) {
        return false;
    } else {
        divmodu32_result_t divmod = divmodu32(inst_num, BITS_PER_BYTE);
        byte_t mask = __get_mask_byte(self, &divmod);
        // byte_t mask = ((byte_t *)self->mask)[divmod.quotient];
        // byte_t *mask = self->mask + divmod.quotient;
        set_flags(mask, 1 << divmod.remainder, claim);
        mem->set(self->mask + divmod.quotient, mask, sizeof(byte_t));

        return true;
    }
}

void hw_claims_clear(hw_claims_t *self) {
    for (int i = 0; i < self->mask_size; i++) {
        ((byte_t *)self->mask)[i] = 0;
    }
}

// void hw_claims_reset(hw_claims_t *self) {
//     hw_claims_clear(self);
//     self->max_allowed = 0;
//     self->min_allowed = 0;
// }

code_t hw_claims_init(hw_claims_t *self, inst_num_t min_allowed, inst_num_t max_allowed) {
    validatec(self != NULL, CODE_NULL_REF);
    validatecsf(min_allowed < max_allowed && max_allowed < HW_CLAIMS_MAX_LEN, CODE_INVALID_ARGS, "min_allowed: %d, max_allowed: %d are out of range", min_allowed, max_allowed);

    divmodu32_result_t divmod = divmodu32(max_allowed, 8);
    self->mask_size = (divmod.quotient + (divmod.remainder > 0 ? 1 : 0));
    if (self->mask_size == 0) {
        return error(CODE_INVALID_SIZE, "cannot create claims with zero size");
    } else if (self->mask_size > HW_CLAIMS_MASK_SIZE_MAX) {
        return error(CODE_INVALID_SIZE, "cannot create claims larger than 32 bytes: %i bytes requested", self->mask_size);
    }
    self->mask = MALLOC0(self->mask_size);
    validate_alloc(self->mask);
    // hw_claims_reset(self);
    self->min_allowed = min_allowed;
    self->max_allowed = max_allowed;

    return CODE_SUCCESS;
}

code_t hw_claims_request_any(hw_claims_t *self, inst_num_t *claim_out) {
    for (inst_num_t i = self->min_allowed; i < self->max_allowed; i++) {
        if (hw_claims_try(self, i, true)) {
            *claim_out = i;
            return CODE_SUCCESS;
        }
    }
    return error(CODE_CLAIM_FAIL, "no resources available");
}

code_t hw_claims_request(hw_claims_t *self, inst_num_t inst_num) {
    if (inst_num < self->min_allowed || inst_num > self->max_allowed) {
        return error(CODE_CLAIM_FAIL, "resource %i is out of range", inst_num);
    }

    if (hw_claims_try(self, inst_num, true)) {
        return CODE_SUCCESS;
    } else {
        return error(CODE_CLAIM_FAIL, "resource %i is already claimed", inst_num);
    }
}

bool hw_claims_is_claimed(hw_claims_t *self, inst_num_t inst_num) {
    divmodu32_result_t divmod = divmodu32(inst_num, 8);
    byte_t mask = __get_mask_byte(self, &divmod);
    // byte_t *mask = self->mask + divmod.quotient;
    return has_flags(mask, 1 << divmod.remainder);
    // set_flags(mask, 1 << divmod.remainder, )
    
    // return (self->mask & (1 << inst_num)) != 0;
}

bool hw_claims_is_available(hw_claims_t *self, inst_num_t inst_num) {
    return !hw_claims_is_claimed(self, inst_num);
    // return (self->mask & (1 << inst_num)) == 0;
}

inst_num_t hw_claims_find_available(hw_claims_t *self) {
    for (inst_num_t i = self->min_allowed; i < self->max_allowed; i++) {
        if (hw_claims_is_available(self, i)) {
            return i;
        }
    }
    return -1;
}

code_t hw_claims_release(hw_claims_t *self, inst_num_t inst_num) {
    if (hw_claims_try(self, inst_num, false)) {
        return CODE_SUCCESS;
    } else {
        return error(CODE_CLAIM_FAIL, "resource %i is not claimed", inst_num);
    }
}

len_t hw_claims_available_count(hw_claims_t *self) {
    len_t count = 0;
    for (inst_num_t i = self->min_allowed; i < self->max_allowed; i++) {
        if (hw_claims_is_claimed(self, i) == false) {
            count++;
        }
    }
    return count;
}

len_t hw_claims_consumed_count(hw_claims_t *self) {
    len_t count = 0;
    for (inst_num_t i = self->min_allowed; i < self->max_allowed; i++) {
        if (hw_claims_is_claimed(self, i) != 0) {
            count++;
        }
    }
    return count;
}

void hw_claims_print(hw_claims_t *self, bool claimed, bool available) {
    for (inst_num_t i = self->min_allowed; i < self->max_allowed; i++) {
        if (hw_claims_is_claimed(self, i)) {
            if (claimed) {
                debug("  -[%i] claimed", i);
            }
        } else {
            if (available) {
                debug("  +[%i] available", i);
            }
        }
    }
}

void hw_claims_dispose(hw_claims_t *self) {
    if (self->mask != NULL) {
        mem->free(self->mask);
        self->mask = NULL;
    }
    self->mask_size = HW_CLAIMS_MASK_SIZE_0;
    self->max_allowed = 0;
    self->min_allowed = 0;
}
