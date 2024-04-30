#pragma once


#include "t3/sys/modules.h"
#include "t3/io/lcd.h"
#include "t3/io/controls.h"
#include "t3/log.h"
#include "t3/io/sn74595.h"
#include "t3/ui/displays/ssd1309.h"

typedef struct {
    module_t base;
    sn74595_t sr;
    rot_ctrl_t rot;
    lcd_t lcd;
    char buf[100];
} menu_module_t;


extern menu_module_t mod_inst;

void menu_hide();
void menu_show();
void menu_init();
void menu_update(module_t *mod);