#include "t3/avr/core.h"
#include <avr/io.h>
#include <util/delay.h>



// void toggle(uint8_t pin) {
//     PORTB ^= _BV(pin);
// }

// void blink(uint8_t pin, int count) {
//     DDRB |= _BV(pin);

//     for (int i = 0; i < count; i++) {
//         // pin.value.set(&pin, !pin.value.get(&pin));
//         toggle(pin);
        
//         // PORTB ^= _BV(PB0);
//         _delay_ms(250);
//     }

//     PORTB &= ~_BV(pin);
//     _delay_ms(500);
// }