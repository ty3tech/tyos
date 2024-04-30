#include "t3/rp2/io.h"
#include "t3/hal/sys.h"
#include "t3/rp2/sys.h"
#include "pico/runtime.h"
#include "hardware/watchdog.h"



void hal_sys_init() {
    stdio_init_all();

    timer_hw->dbgpause = 0;

    if (watchdog_caused_reboot()) {
        printf("Rebooted by Watchdog!\n");
    } else {
        printf("Clean boot\n");
    }

}