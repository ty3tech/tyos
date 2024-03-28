#include "t3/avr/core.h"
#include "t3/hal/io.h"
#include <avr/io.h>
#include <avr/common.h>
#include <util/setbaud.h>


// DDxn PORTxn  PUD I/O     Pull-up Comment
//             (in MCUCR)
// 0    0       X   Input   No      Tri-state (Hi-Z)
// 0    1       0   Input   Yes     Pxn will source current if ext. pulled low
// 0    1       1   Input   No      Tri-state (Hi-Z)
// 1    0       X   Output  No      Output Low (Sink)
// 1    1       X   Output  No      Output High (Source)


#define NPORTS 4
#define NPINS_PER_PORT 8
#define NPINS (NPORTS * NPINS_PER_PORT)
#define SFT_PIN_OFF 0 // pin value
#define SFT_DDR_OFF 1 // pin dir
#define SFT_PORT_OFF 2 // sink/source
#define REG_PER_PORT 3

#define __PIN(pin) (pin % NPINS_PER_PORT)
#define __PORT(pin) (pin / NPINS_PER_PORT)

#define __RPIN(pin) _SFR_IO8(((__PORT(pin) * REG_PER_PORT) + SFT_PIN_OFF))
#define __RDDR(pin) _SFR_IO8(((__PORT(pin) * REG_PER_PORT) + SFT_DDR_OFF))
#define __RPORT(pin) _SFR_IO8(((__PORT(pin) * REG_PER_PORT) + SFT_PORT_OFF))

#define __PIN_BIT(pin) _BV(__PIN(pin))

#define PIN_ON(pin) (__RPIN(pin)) |= __PIN_BIT(pin)
#define PIN_OFF(pin) (__RPIN(pin)) &= ~__PIN_BIT(pin)

#define DDR_ON(pin) (__RDDR(pin)) |= __PIN_BIT(pin)
#define DDR_OFF(pin) (__RDDR(pin)) &= ~__PIN_BIT(pin)

#define PORT_ON(pin) (__RPORT(pin)) |= __PIN_BIT(pin)
#define PORT_OFF(pin) (__RPORT(pin)) &= ~__PIN_BIT(pin)



void hal_io_pin_init(pin_number_t pin_num) {
    // TODO: reset state and wake from sleep
}

void hal_io_pin_write(pin_number_t pin_num, bool value) {
    if (value) {
        PIN_ON(pin_num);
    } else {
        PIN_OFF(pin_num);
    }
}

bool hal_io_pin_read(pin_number_t pin_num) {
    return __RPIN(pin_num) & __PIN_BIT(pin_num) == 1;
}

void hal_io_pin_set_dir(pin_number_t pin_num, io_dir_t dir) {
    if (dir == IO_DIR_IN) {
        DDR_OFF(pin_num);
    } else if (dir == IO_DIR_OUT) {
        DDR_ON(pin_num);
    }
}

void hal_io_pin_set_pull(pin_number_t pin_num, io_pull_t pull) {
    // TODO: float state and PUD register
    if (pull == IO_PULL_UP) {
        PORT_ON(pin_num);
    } else {
        PORT_OFF(pin_num);
    }
}

void hal_io_pin_deinit(pin_number_t pin_num) {
    // TODO: reset state and put back to sleep
}