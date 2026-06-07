#include "t3/modules/examples/lvglex/module.h"
#include "t3/gui/t3_lvgl.h"
#include "t3/sys/kernel.h"


static lvgl_scene_t __scene;
static lv_obj_t *__label1;
static bool __is_active = false;

static code_t __init_example() {
    return lvgl_scene_init(&__scene, &lvglex_mod.lvgl, "example1", NULL);
}

static lvgl_scene_t *__start_example() {
    if (!__is_active) {
        /*Change the active screen's background color*/
        lv_obj_set_style_bg_color(lv_screen_active(), lv_color_make(0, 0, 0), LV_PART_MAIN);

        /*Create a white label, set its text and align it to the center*/
        __label1 = lv_label_create(lv_screen_active());
        lv_label_set_text(__label1, "Hello world");
        lv_obj_set_style_text_color(__label1, lv_color_hex(0xffffff), LV_PART_MAIN);
        lv_obj_align(__label1, LV_ALIGN_CENTER, 0, 0);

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