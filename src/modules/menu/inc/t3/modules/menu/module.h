#pragma once

#include "t3/modules/menu/config.h"

#include "t3/sys/modules.h"
#include "t3/io/uart.h"
#include "t3/io/lcd.h"
#include "t3/io/controls.h"
#include "t3/core/log.h"
#include "t3/io/snx4595.h"
#include "t3/sys/kernel.h"
#include "t3/sys/messages.h"
#include "t3/gui/menu.h"



typedef struct {
    menu_item_t main;
    menu_item_t controls;
    menu_item_t settings;
    menu_item_t exit;
    menu_state_t state;
} menu_t;

typedef struct {
    module_t base;
    uart_t *comm_uart;
    snx4595_t sr;
    rot_ctrl_t rot;
    lcd_t lcd;
    char buf[100];
    pot_ctrl_t pot1;
    pot_ctrl_t pot2;
    pot_ctrl_t pot3;
} menu_module_t;


extern menu_t menu;
extern menu_module_t mod;
extern menu_item_t main_menu;
extern menu_state_t menu_state;
extern lcd_t *lcd;

void menu_hide();
void menu_show();
code_t menu_init();
code_t menu_get_comm_streams(stream_t **send, stream_t **recv);
code_t menu_start();
code_t menu_update();
code_t menu_exit();

void menu_item_back();
void add_back_menu_item(menu_item_t *menu);

void module_comms_init();
void module_comms_update();

void test_serializer();