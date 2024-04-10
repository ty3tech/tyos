#include "t3/core.h"
#include "t3/time.h"
#include "t3/log.h"
#include "t3/sys/os.h"
#include "t3/hal/sys.h"
#include "t3/io/pins.h"

os_state_t os_state = OS_STATE_STARTING;
io_pin_t pin1;

int main(void) {
    hal_sys_init();

    log_init(true, NULL, NULL);
    io_pin_init(&pin1, NULL, 0, true);

    os_state = OS_STATE_RUNNING;

    while (os_state == OS_STATE_RUNNING) {
        sleep(500, TIME_PREC_MS);
        io_pin_toggle(&pin1);
        debug("gtrpal still alive");
    }

    os_state = OS_STATE_STOPPING;

    os_state = OS_STATE_STOPPED;

    return 0;
}
