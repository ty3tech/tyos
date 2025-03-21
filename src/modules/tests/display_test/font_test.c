#include "t3/modules/tests/display_test/module.h"



#if GUI_MODE_DEFAULT == GUI_MODE_IMMEDIATE

static nuklear_scene_t __font_scene;
static time_base_t __font_test_elapsed = 0;
char __font_test_text_buf[64];

static code_t __font_test_update(nuklear_scene_t *scene) {
    return CODE_SUCCESS;
}

static code_t __font_test_draw(nuklear_scene_t *scene) {
    struct nk_context *ctx = &scene->iface->ctx;
    size2_t *bounds = &scene->base.base.bounds.size;
    canvas_t *canvas = scene->iface->canvas;

    nk_layout_row_static(ctx, 20, bounds->width, 1);
    nk_label_colored(ctx, "Font Test", NK_TEXT_CENTERED, nk_rgb(255, 255, 255));
    // sprintf(__font_test_text_buf, "Current Font: %s", canvas_get_default_font(canvas)->);
    nk_layout_row_static(ctx, 20, bounds->width, 1);
    nk_label_colored(ctx, "Current Font: ", NK_TEXT_CENTERED, nk_rgb(200, 255, 55));

    
    return CODE_SUCCESS;
}

void font_test_init() {
    nuklear_scene_init(&__font_scene, &mod.nuke, "font_test", &mod.theme,
        __font_test_draw, __font_test_update, NULL, NULL, NULL);
}

void font_test_update() {
    __font_test_elapsed += sys.clk.elapsed;
}

#elif GUI_MODE_DEFAULT == GUI_MODE_RETAINED


#endif


