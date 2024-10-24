#include "t3/hal/cpu.h"
#include "esp_cpu.h"
#include "esp_chip_info.h"


code_t hal_cpu_core_init(cpu_core_t *cpu, inst_num_t core_num) {
    // TODO: anything here? any impl struct?
    // esp_chip_info_t chip_info;
    // esp_chip_info(&chip_info);
    cpu->impl = NULL;

    return CODE_SUCCESS;
}

inst_num_t hal_cpu_get_core_num() {
    return esp_cpu_get_core_id();
}
