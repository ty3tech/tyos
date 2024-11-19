#include "t3/esp32/core.h"
#include "t3/hal/irq.h"
#include "esp_intr_types.h"
#include "esp_intr_alloc.h"
#include "esp_systick_etm.h"


code_t hal_irq_init(irq_t *self) {
    esp_intr_cpu_affinity_t affinity = ESP_INTR_CPU_AFFINITY_AUTO;

    if (self->type == IRQ_TYPE_OS) {
        affinity = ESP_INTR_CPU_AFFINITY_0;

        intr_handle_t handle;
        hal_try_fail(esp_intr_alloc(
            ETS_INTERNAL_TIMER2_INTR_SOURCE, 
            ESP_INTR_FLAG_LEVEL3 | ESP_INTR_FLAG_IRAM,
            self->handler,
            self,
            &handle
        ));

        hal_try_fail(esp_intr_enable(handle));

        self->impl = handle;
    } else {
        return CODE_UNIMPLEMENTED;
    }
    
    return CODE_SUCCESS;
}

code_t hal_irq_enable(irq_t *self, irq_handler_tr handler);
code_t hal_irq_disable(irq_t *self);
code_t hal_irq_set_priority(irq_t *irq, priority_t new_priority);
inst_num_t hal_irq_get_type_inst(irq_type_t irq_type, inst_num_t sub_inst_num);

// TODO: these should just be GPIO events using the same type system as other irq
void hal_io_irq_configure(pin_number_t pin_num, io_event_t event_mask, bool enabled, io_event_handler_d handler);
void hal_io_irq_set_enabled(pin_number_t pin_num, io_event_t event_mask, bool enabled);
