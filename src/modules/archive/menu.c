#include "gtr_pal.h"
#include "t3/log.h"

uint32_t i = 0;
lcd_t *lcd;
char buf[100];
bool clear = false;;

void *__menu_rotate(event_t *event, void *sender, void *args) {
    rot_ctrl_t *rot = (rot_ctrl_t*)sender;
    debug("menu rotated %i", rot->dir);
    lcd_shift_cursor(lcd, rot->dir);
}

void *__menu_press(event_t *event, void *sender, void *args) {
    debug("menu pressed");
    if (clear) {
        lcd_clear(lcd);
    } else {
        lcd_write(lcd, "testing123");
    }
}

void *__menu_release(event_t *event, void *sender, void *args) {
    debug("menu released");
}

void menu_init(binary_hell_t *app) {
    debug("initializing menu");
    lcd = &app->board.lcd;
    // lcd_set_display(lcd, true, true, true);
    // lcd_set_entry_mode(lcd, false, false);
    // lcd_set_function(lcd, false, true, false);
    lcd->text.set(lcd, "loading...");

    event_subscribe(&app->board.rot1.on_rotate, &__menu_rotate);
    event_subscribe(&app->board.rot1.sw.on_pressed, &__menu_press);
    event_subscribe(&app->board.rot1.sw.on_released, &__menu_release);
}

void menu_update() {

}