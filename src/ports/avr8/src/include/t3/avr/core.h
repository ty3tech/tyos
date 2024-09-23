#pragma once

#include <stdfix.h>
#include <avr/builtins.h>
#include <avr/common.h>
#include <avr/io.h>
#include "t3/hal/core.h"


 
typedef struct { 
 bool f0:1; 
 bool f1:1; 
 bool f2:1; 
 bool f3:1; 
 bool f4:1; 
 bool f5:1; 
 bool f6:1; 
 bool f7:1; 
} packed_bool;




// void blink(uint8_t pin, int count);
// void toggle(uint8_t pin);