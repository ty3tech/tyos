#include "t3/hal/claims.h"



//**** HW_CLAIM FUNCTIONS ****//

bool hw_claims_try(hw_claims_t *self, inst_num_t inst_num, bool claim) {
    if (claim && hw_claims_is_claimed(self, inst_num)) {
        return false;
    } else if (!claim && hw_claims_is_available(self, inst_num)) {
        return false;
    } else {
        set_flags(self->mask, 1 << inst_num, claim);
        return true;
    }
}

void hw_claims_reset(hw_claims_t *self) {
    self->mask = 0;
    self->max_allowed = 0;
    self->min_allowed = 0;
}

void hw_claims_init(hw_claims_t *self, inst_num_t min_allowed, inst_num_t max_allowed) {
    hw_claims_reset(self);
    self->min_allowed = min_allowed;
    self->max_allowed = max_allowed;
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
    return (self->mask & (1 << inst_num)) != 0;
}

bool hw_claims_is_available(hw_claims_t *self, inst_num_t inst_num) {
    return (self->mask & (1 << inst_num)) == 0;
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
