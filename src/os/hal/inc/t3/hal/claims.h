#pragma once


#include "t3/hal/core.h"


typedef uint16_t claims_mask16_t;
typedef uint32_t claims_mask_t;
typedef uint64_t claims_mask64_t;

typedef enum {
    HW_CLAIMS_MASK_SIZE_0 = 0,
    HW_CLAIMS_MASK_SIZE_8 = 1,
    HW_CLAIMS_MASK_SIZE_16 = 2,
    HW_CLAIMS_MASK_SIZE_32 = 4,
    HW_CLAIMS_MASK_SIZE_64 = 8,
    HW_CLAIMS_MASK_SIZE_128 = 16,
    HW_CLAIMS_MASK_SIZE_256 = 32,
    HW_CLAIMS_MASK_SIZE_MAX = HW_CLAIMS_MASK_SIZE_256,
} hw_claims_mask_size_t;

#define HW_CLAIMS_MAX_LEN (HW_CLAIMS_MASK_SIZE_MAX * BITS_PER_BYTE)

// TODO: void *claimants;
typedef struct {
    void *mask;
    hw_claims_mask_size_t mask_size;
    inst_num_t min_allowed;
    inst_num_t max_allowed;
} hw_claims_t;

// typedef struct {
//     hw_claims_t base;
//     claims_mask64_t mask;
// } hw_claims64_t;



code_t hw_claims_init(hw_claims_t *self, inst_num_t min_allowed, inst_num_t max_allowed);
void hw_claims_clear(hw_claims_t *self);
// void hw_claims_reset(hw_claims_t *self);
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
void hw_claims_dispose(hw_claims_t *self);