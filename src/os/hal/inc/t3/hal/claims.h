#pragma once


#include "t3/hal/core.h"


typedef unsigned int claims_mask_t;

typedef struct {
    claims_mask_t mask;
    // TODO: void *claimants;
    inst_num_t min_allowed;
    inst_num_t max_allowed;
} hw_claims_t;



void hw_claims_init(hw_claims_t *self, inst_num_t min_allowed, inst_num_t max_allowed);
void hw_claims_reset(hw_claims_t *self);
bool hw_claims_try(hw_claims_t *self, inst_num_t inst_num, bool claim);
code_t hw_claims_request_any(hw_claims_t *self, inst_num_t *claim_out);
code_t hw_claims_request(hw_claims_t *self, inst_num_t inst_num);
code_t hw_claims_release(hw_claims_t *claims, inst_num_t inst_num);
inst_num_t hw_claims_find_available(hw_claims_t *self);
len_t hw_claims_available_count(hw_claims_t *claims);
len_t hw_claims_consumed_count(hw_claims_t *claims);
void hw_claims_print(hw_claims_t *claims, bool claimed, bool available);
bool hw_claims_is_claimed(hw_claims_t *self, inst_num_t inst_num);
bool hw_claims_is_available(hw_claims_t *self, inst_num_t inst_num);