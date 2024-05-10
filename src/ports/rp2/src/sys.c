#include "t3/rp2/io.h"
#include "t3/hal/sys.h"
#include "t3/rp2/sys.h"
#include "t3/rp2/proc.h"
#include "t3/hal/proc.h"
#include "pico/runtime.h"
#include "hardware/watchdog.h"


void hal_sys_init() {
    stdio_init_all();
    adc_init();

    rp2_async_proc_reset();

    if (watchdog_caused_reboot()) {
        printf("Rebooted by Watchdog!\n");
    } else {
        printf("Clean boot\n");
    }
}