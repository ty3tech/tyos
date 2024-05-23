#include "t3/rp2/core.h"


inline ptr_t get_flash_start() {
    extern unsigned int __flash_persistent_start[];
    return __flash_persistent_start;
}