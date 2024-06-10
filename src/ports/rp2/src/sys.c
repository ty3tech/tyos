#include "t3/rp2/core.h"
#include "t3/rp2/io.h"
#include "t3/hal/sys.h"
#include "t3/rp2/proc.h"
#include "t3/rp2/net.h"
#include "t3/hal/proc.h"
#include "pico/runtime.h"
#include "hardware/watchdog.h"
#include "hardware/adc.h"


code_t hal_sys_init() {
    code_t result = CODE_SUCCESS;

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

    uart_set_translate_crlf(uart0, false);
    uart_set_translate_crlf(uart1, false);

#if OS_CAPS_NET_WIFI || OS_CAPS_NET_BLE
    result = rp2_net_init();
#endif
    
    return result;
}

code_t hal_sys_deinit() {
    code_t result = CODE_SUCCESS;

#if OS_CAPS_NET_WIFI || OS_CAPS_NET_BLE
    result = rp2_net_deinit();
#endif

    return result;
}