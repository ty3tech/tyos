#include "t3/modules/tests/display_test/module.h"



#define FONT_TEST_DURATION_SEC 5

#if OS_CAPS(GUI_NUKLEAR)


typedef struct {
    gui_engine_t gui;
    gui_theme_t theme;
    nuklear_interface_t nuke;
    gui_interface_t *iface;
    // per context, so that the test can run on several displays at the same time.
    // (the font being shown, below, is still shared: all displays show the same one.)
    nuklear_scene_t scene;
} font_test_context_t;


font_size_t MAX_FONT_SIZE = 0;
font_size_t MIN_FONT_SIZE = 0;
#define FONT_STEP 1
#define ROTATE_INTERVAL 2.0

volatile static time_base_t __font_test_elapsed = 0;
static ticks_t __last_rotate_ticks = 0;
static ticks_t __ticks_elapsed = 0;
static char __font_test_text_buf[64];
static font_family_t *current_font_family = NULL;
static font_t *current_font = NULL;
static font_size_t current_font_size = 0;
static font_size_t current_font_max_size = 0;
static font_t *current_font_max = NULL;
static component_log_t __log;
static struct nk_scroll __scroll_left = {0};
static struct nk_scroll __scroll_right = {0};
static color_channels_t font_color;

#define _verbose(_msg, ...) component_verbose(&__log, _msg OPT_VARGS(__VA_ARGS__))
#define _info(_msg, ...) component_info(&__log, _msg OPT_VARGS(__VA_ARGS__))
#define _error(_code, _msg, ...) component_error(&__log, _code, _msg OPT_VARGS(__VA_ARGS__))

static void __font_test_rotate_font(nuklear_scene_t *scene) {
    _verbose("rotating out font: %s[%u]", debug_name_get(current_font), current_font_size);
    current_font = NULL;

    if (current_font_family == NULL) {
        current_font_family = font_family_find(0);
        current_font_max_size = current_font_family->sizes[current_font_family->font_count - 1];
        current_font_max = current_font_family->fonts[current_font_family->font_count - 1];
    }

    while (current_font == NULL) {
        current_font_size += FONT_STEP;
    
        if (current_font_size > MAX_FONT_SIZE) {
            current_font_size = MIN_FONT_SIZE;
            current_font_family = font_family_find(current_font_family->id + 1);
            if (current_font_family == NULL) {
                current_font_family = font_family_find(0);
                current_font_max_size = current_font_family->sizes[current_font_family->font_count - 1];
                current_font_max = current_font_family->fonts[current_font_family->font_count - 1];
            }
        }

        current_font = font_family_get_size(current_font_family, current_font_size);
    }

    font_color = color_channels_random(scene->base.base.engine->canvas->surface->color_mode);

    canvas_set_default_font(scene->base.base.engine->canvas, current_font);
    _info("rotated in font: %s[%u]", debug_name_get(current_font), current_font_size);
}

static code_t __font_test_update(nuklear_scene_t *scene) {
    // __font_test_elapsed += sys.clk.elapsed;

    ticks_t now = get_ticks();
    __ticks_elapsed = now - __last_rotate_ticks;

    if (__last_rotate_ticks == 0 || time_convert(__ticks_elapsed, TIME_PREC_TICKS, TIME_PREC_MS) > 1000) {
        __font_test_rotate_font(scene);
        __last_rotate_ticks = now;
    }

    // if (current_font == NULL || __font_test_elapsed > 1) {
    //     __font_test_rotate_font();
    //     __font_test_elapsed = 0;
    // }
    
    return CODE_SUCCESS;
}

static code_t __font_test_draw(nuklear_scene_t *scene) {
    if (current_font == NULL) {
        return _error(CODE_NULL_REF, "__font_test_draw: current font is NULL");
    }

    struct nk_context *ctx = &scene->iface->ctx;
    size2_t *bounds = &scene->base.base.bounds.size;
    canvas_t *canvas = scene->iface->canvas;

    // nk_style_push_color(ctx, NULL, color_to_nk(font_color, canvas->surface->color_mode));
    nk_push_font(ctx, current_font_max);
    nk_layout_row_static(ctx, MAX_FONT_SIZE + 6, bounds->width, 1);
    // sprintf(__font_test_text_buf, "%s: %u", current_font_family->debug_name, current_font_size);
    // nk_label_colored(ctx, __font_test_text_buf, NK_TEXT_CENTERED, color_to_nk(font_color, canvas->surface->color_mode));
    nk_labelf_colored_wrap(ctx, nk_rgb(255, 255, 255), "%s: %u", debug_name_get(current_font_family), current_font_size);
    nk_pop_font(ctx);

    // nk_layout_row_static(ctx, 20, bounds->width, 1);
    // sprintf(__font_test_text_buf, "Current Font: %s", current_font->debug_name);
    // nk_label_colored(ctx, __font_test_text_buf, NK_TEXT_LEFT, nk_rgb(200, 255, 55));

    nk_push_font(ctx, current_font);
    // nk_layout_row_static(ctx, bounds->height - (MAX_FONT_SIZE + 12), bounds->width, 2);
    nk_layout_row_dynamic(ctx, bounds->height - (MAX_FONT_SIZE + 12), 2);
    if (nk_group_scrolled_begin(ctx, &__scroll_left, "left", 0))
    {
        nk_layout_row_static(ctx, bounds->height - (MAX_FONT_SIZE + 6), bounds->width / 2, 1);
        nk_label_colored_wrap(ctx, "the lazy dog jumped over the quick brown fox. the lazy dog jumped over the quick brown fox.", 
            color_channels_to_nk(&font_color));
        nk_group_end(ctx);
    }
    if (nk_group_scrolled_begin(ctx, &__scroll_right, "right", 0))
    {
        nk_layout_row_static(ctx, bounds->height - (MAX_FONT_SIZE + 6), bounds->width / 2, 1);
        nk_label_colored_wrap(ctx, "Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed do eiusmod tempor incididunt ut labore et dolore magna aliqua.", 
            color_channels_to_nk(&font_color));
        nk_group_end(ctx);
    }

    nk_pop_font(ctx);
    // nk_style_pop_color(ctx);
    
    return CODE_SUCCESS;
}

static code_t __update(display_tester_t *tester) {
    font_test_context_t *ctx = tester->context;
    try_fail_seq(
        gui_engine_update(&ctx->gui),
        gui_engine_draw(&ctx->gui)
    );

    if (tester->state->test_elapsed >= FONT_TEST_DURATION_SEC) {
        return CODE_COMPLETED;
    } else {
        return CODE_SUCCESS;
    }
}

static void __dispose(display_tester_t *tester) {
    if (tester == NULL || tester->context == NULL) {
        return;
    }
    font_test_context_t *ctx = tester->context;
    gui_engine_dispose(&ctx->gui);
    FREE(ctx);
}

code_t font_test_init(display_tester_t *tester) {
    // canvas.surface->alpha_compositing_op = ALPHA_COMPOSITING_OVER;
    font_test_context_t *ctx = MALLOC0(sizeof(font_test_context_t));
    tester->context = ctx;
    tester->update = __update;
    tester->dispose = __dispose;

    
    
    try_fail(nuklear_init(&ctx->nuke, &tester->state->canvas, NULL));
    try_fail(gui_engine_init(&ctx->gui, &ctx->nuke.base.base, &tester->state->canvas, &GUI_ENGINE_CONFIG()));
    
    log_config_t cfg = LOG_CONFIG();
    component_log_init(&__log, NULL, "font_test", &cfg);

    for (int i = 0; i < FONT_FAMILY_COUNT; i++) {
        font_family_t *font_family = font_family_find(i);
        if (font_family != NULL) {
            _info("found font family: %s", debug_name_get(font_family));
            if (font_family->font_count > 0) {
                _info("found %u fonts", font_family->font_count);
                for (int j = 0; j < font_family->font_count; j++) {
                    if (MIN_FONT_SIZE == 0 || font_family->sizes[j] < MIN_FONT_SIZE) {
                        MIN_FONT_SIZE = font_family->sizes[j];
                    }
                    if (MAX_FONT_SIZE == 0 || font_family->sizes[j] > MAX_FONT_SIZE) {
                        MAX_FONT_SIZE = font_family->sizes[j];
                    }
                }
            } else {
                _error(CODE_NULL_REF, "no fonts found in family %i", i);
            }
        } else {
            _error(CODE_NULL_REF, "font family %i not found", i);
        }
    }

    _info("min font size: %u", MIN_FONT_SIZE);
    _info("max font size: %u", MAX_FONT_SIZE);

    current_font_size = MIN_FONT_SIZE;
    current_font_max_size = MAX_FONT_SIZE;
    
    if (tester->state->fill_color == RGB(0, 0, 0)) {
        ctx->theme = GUI_THEME(DARK);
    } else {
        ctx->theme = GUI_THEME(LIGHT);
    }
    
    nuklear_scene_config_t scene_cfg = NUKLEAR_SCENE_CONFIG();
    scene_cfg.theme = &ctx->theme;
    scene_cfg.draw_handler = __font_test_draw;
    scene_cfg.update_handler = __font_test_update;
    
    try_fail(nuklear_scene_init(&ctx->scene, &ctx->nuke, "font_test", &scene_cfg));
    // nuklear_scene_init(&__font_scene, &display_test_mod.nuke, "font_test", &display_test_mod.theme,
    //     __font_test_draw, __font_test_update, NULL, NULL, NULL);
    try_fail(gui_engine_set_scene(&ctx->gui, &ctx->scene.base.base));

    __font_test_rotate_font(&ctx->scene);

    return CODE_SUCCESS;
}


#endif


