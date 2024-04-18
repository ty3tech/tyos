
#include <stdint.h>
#include <stdlib.h>


#define F_CPU 16000000UL	/* CPU clock in Hertz */
#define BAUD 115200

#include <avr/eeprom.h>
#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <avr/sleep.h>
#include <avr/wdt.h>
#include <util/delay.h>
#include <util/setbaud.h>


volatile char rxbuff;

#define CONTROL_PORT PORTD
#define CONTROL_DDR  DDRD
#define CLOCKOUT     PD6


#  define USART_RXC_vect USART_RX_vect
#  define UDR     UDR0
#  define UCSRA   UCSR0A
#  define UCSRB   UCSR0B
#  define FE      FE0
#  define TXEN    TXEN0
#  define RXEN    RXEN0
#  define RXCIE   RXCIE0
#  define UDRE    UDRE0
#  define U2X     U2X0
#  define UBRRL   UBRR0L

#define SOFTCLOCK_FREQ 100	/* internal software clock */
/*
 * Do all the startup-time peripheral initializations.
 */
static void
ioinit(void)
{
    // UBRR0L = 103;
    UBRR0L = UBRRL_VALUE;
    UBRR0H = UBRRH_VALUE;
  UCSRA = _BV(U2X);		/* improves baud rate error @ F_CPU = 1 MHz */
  UCSRB = _BV(TXEN)|_BV(RXEN); /* tx/rx enable, rx complete intr */
//   UBRRL = (F_CPU / (8 * 9600)) - 1;  /* 9600 Bd */



    UCSR0C = (3 << UCSZ00); // 8-bits
    // UCSR0C |= (1 << USBS0); // 1 stop bit
}

/*
 * Some simple UART IO functions.
 */

/*
 * Send character c down the UART Tx, wait until tx holding register
 * is empty.
 */
static void
putchr(char c)
{

  loop_until_bit_is_set(UCSRA, UDRE);
  UDR = c;
}

/*
 * Send a C (NUL-terminated) string down the UART Tx.
 */
static void
printstr(const char *s)
{

  while (*s)
    {
      if (*s == '\n')
	putchr('\r');
      putchr(*s++);
    }
}

/*
 * Same as above, but the string is located in program memory,
 * so "lpm" instructions are needed to fetch it.
 */
static void
printstr_p(const char *s)
{
  char c;

  for (c = pgm_read_byte(s); c; ++s, c = pgm_read_byte(s))
    {
      if (c == '\n')
	putchr('\r');
      putchr(c);
    }
}


void main(void) {
  ioinit();

    for (;;) {
        printstr("uart test works!\n");
        _delay_ms(500);
    }
}