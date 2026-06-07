#include "t3/modules/examples/lvglex/module.h"
#include "t3/gui/t3_lvgl.h"
#include "t3/sys/kernel.h"


static lvgl_scene_t __scene;
static lv_obj_t *__btn1;
static lv_obj_t *__label1;
static bool __is_active = false;

static code_t __init_example() {
    return lvgl_scene_init(&__scene, &lvglex_mod.lvgl, "example2", NULL);
}

static void btn_event_cb(lv_event_t * e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * btn = lv_event_get_target_obj(e);
    if(code == LV_EVENT_CLICKED) {
        static uint8_t cnt = 0;
        cnt++;

        /*Get the first child of the button which is the label and change its text*/
        lv_obj_t * label = lv_obj_get_child(btn, 0);
        lv_label_set_text_fmt(label, "Button: %d", cnt);
    }
}

static lvgl_scene_t *__start_example() {
    if (!__is_active) {
        __btn1 = lv_button_create(lv_screen_active());     /*Add a button the current screen*/
        lv_obj_set_pos(__btn1, 10, 10);                            /*Set its position*/
        lv_obj_set_size(__btn1, 120, 50);                          /*Set its size*/
        lv_obj_add_event_cb(__btn1, btn_event_cb, LV_EVENT_ALL, NULL);           /*Assign a callback to the button*/

        __label1 = lv_label_create(__btn1);          /*Add a label to the button*/
        lv_label_set_text(__label1, "Button");                     /*Set the labels text*/
        lv_obj_center(__label1);

        __is_active = true;
    }

    return &__scene;
}

static void __stop_example() {
    if (!__is_active) {
        return;
    }

    lv_obj_del(__label1);
    __label1 = NULL;
    __is_active = false;
}


static lvgl_example_t __example = {
    .init = __init_example,
    .start = __start_example,
    .stop = __stop_example,
};

STARTUP_TASK(lvglex_register_example, PRIORITY_DEFAULT, &__example);