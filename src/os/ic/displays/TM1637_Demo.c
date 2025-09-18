/*
 *  Demonstration for TM1637 driver
 *  -- Jon McPhalen
 *  -- 20 DEC 2019
 */

#include "t3/core.h"

#if OS_CAPS(IC_DISPLAYS_TM1637)

#include "simpletools.h"
#include "tm1637.h"


#define  NO        0
#define  YES       1

#define  CLK       4
#define  DIO       5

#define  WIDTH     6
#define  DPOINTS   YES   
#define  HAS_BTNS  YES
#define  COLON     NO  


char message[] = "      HELLO      ";
char nstr[11];

uint8_t animate[] = { 0x5C, 0x5C, 0x5C, 0x5C, 0x5C, 0x5C, 0x63, 0x5C, 0x5C, 0x5C, 0x5C, 0x5C, 0x5C };  


void scroll_text(char *str)
{
  for (;;) {
    if (*str == '\0') 
      return;
    else {
      tm1637_str(0, str, WIDTH);
      pause(125);
      str++; 
    }        
  } 
}  


void buttons_demo()
{
  uint8_t btn;
  
  if (HAS_BTNS != YES)
    return;
    
  tm1637_clear();
  
  if (WIDTH == 6)
    tm1637_str(0, "btn", 3);
    
  for (uint8_t i = 0; i < 100; i++) {
    btn = tm1637_rd_button();
    if (btn > 9)
      tm1637_set_digit(4, btn/10, 0);
    tm1637_set_digit(5, btn%10, 0);
    pause(50);
  } 
  
  tm1637_clear(); 
}


void buffer_demo(uint8_t *buf)
{
  for (uint8_t i = 0; i <= WIDTH; i++) {
    tm1637_wr_buf(0, buf, WIDTH);
    pause(125);
    buf++;       
  } 
}  


void main()
{
  if (tm1637_setup(CLK, DIO, WIDTH) == 0) {
    tm1637_clear();
    tm1637_display_on(3);
    while (1) {
      scroll_text(message); 
      buttons_demo();
      buffer_demo(animate); 
    }        
  }    
}

#endif