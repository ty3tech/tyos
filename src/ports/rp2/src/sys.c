#include "t3/rp2/core.h"
#include "t3/rp2/io.h"
#include "t3/hal/sys.h"
#include "t3/rp2/proc.h"
#include "t3/hal/proc.h"
#include "pico/runtime.h"
#include "hardware/watchdog.h"
#include "hardware/adc.h"


void hal_sys_init() {
    stdio_init_all();
    adc_init();
    adc_run(false);
    adc_fifo_drain();

    rp2_async_proc_reset();

    if (watchdog_caused_reboot()) {
        printf("Rebooted by Watchdog!\n");
    } else {
        printf("Clean boot\n");
    }
}