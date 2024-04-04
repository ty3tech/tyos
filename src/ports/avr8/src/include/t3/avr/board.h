#pragma once

#ifndef __AVR_ATmega324P__
#define __AVR_ATmega324P__
#endif

#include "t3/avr/core.h"
#include "t3/io/board.h"

#if defined (__AVR_ATmega324P__)
#include "atmega324p.h"
#else
#error "Undefined or unsupported AVR board"
#endif


void avr_board_init(avr_board_t *board);