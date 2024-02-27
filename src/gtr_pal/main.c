#include <stdio.h>
#include "pico/stdlib.h"
#include "freq_mon.h"

int main() {
    stdio_init_all();
    
    printf("frequency monitor starting...\n");

    freq_mon_t *mon = freq_mon_begin(15);
    bool was_idle = true;

    printf("frequency monitor running\n");
    
    while (true) {
        if (was_idle && !freq_mon_is_idle(mon)) {
            // monitor started
            printf("monitoring started...\n");
            was_idle = false;
        } else if (!was_idle && freq_mon_is_idle(mon)) {
            printf("monitoring ended:\n");
            freq_mon_print(mon);
            was_idle = true;
        }

        sleep_ms(10);
    }

    freq_mon_end(mon);
}
