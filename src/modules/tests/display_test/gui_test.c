#include "t3/modules/tests/display_test/module.h"

#include "t3/gui/elements.h"
#include "t3/props.h"
#include "t3/gui/fonts/ascii.h"

#define TILE_HEIGHT 15
#define GUI_TEST_DURATION_SEC 5


frame_t clean_frames = 0;

// which of a context's props is which
#define PROP_FPS 0
#define PROP_DPS 1
#define PROP_FRAME_COUNT 2
#define PROP_ELAPSED 3
#define PROP_DPF 4
#define PROP_COUNT 5

#if OS_CAPS(GUI_ELEMENTS)

typedef struct {
    gui_engine_t gui;
    gui_theme_t theme;
    gui_interface_elements_t elements;
    gui_interface_t *iface;
    // everything the scene is made of belongs to the context, so that the test can run
    // on several displays at the same time. as file-level variables these were shared:
    // the display that finished first disposed of the scene the other was still drawing.
    gui_scene_elements_t scene;
    gui_label_t labels[4];
    gui_shape_t tiles[4];
    prop_t props[PROP_COUNT];
    round_rect2_t tile_rect;
} gui_test_context_t;

color_t bg = COLOR_BLACK;
color_t fg = GRAYSCALE(255);

char __label_text_buf[32];

void *__get_fps(prop_t *prop) {
    sprintf(__label_text_buf, "fps: %.3f", fps);
    return __label_text_buf;
}

void *__get_dps(prop_t *prop) {
    sprintf(__label_text_buf, "dps: %.3f", dps);
    return __label_text_buf;
}

void *__get_frames(prop_t *prop) {
    sprintf(__label_text_buf, "frames: %u", frame_count);
    return __label_text_buf;
}

void *__get_elapsed(prop_t *prop) {
    sprintf(__label_text_buf, "elapsed: %.3f", elapsed_total);
    return __label_text_buf;
}

void *__get_dpf(prop_t *prop) {
    sprintf(__label_text_buf, "dpf: %u", dpf);
    return __label_text_buf;
}

static void __add_tile(gui_test_context_t *ctx, len_t i, shape_params_t *shape_params, shape_t *tile_shape, dim_t *bottom) {
    gui_shape_t *tile = &ctx->tiles[i];
    shape_copy(&shape_params->shape, tile_shape);
    round_rect2_t *rrect = (round_rect2_t *)shape_params->shape.data;
    rrect->rect.tl.y = *bottom + (i > 0 ? 1 : 0);
    rrect->rect.br.y = rrect->rect.tl.y + TILE_HEIGHT;
    gui_shape_init(tile, shape_params);
    gui_scene_add_element(&ctx->scene, &tile->base.base);
    *bottom = rrect->rect.br.y;

    label_params_t label_params = LABEL_PARAMS();
    label_params.text_prop = &ctx->props[i];
    // demonstrates two different ways of setting nullables
    nullable_set(&label_params.base.style.left, DATATYPE_LEN16, 4);
    nullable_set(&label_params.base.style.top, DATATYPE_LEN16, 4);
    nullable_set(&label_params.base.style.width, DATATYPE_LEN16, 100);
    nullable_set(&label_params.base.style.height, DATATYPE_LEN16, 12);
    label_params.base.style.left = (nullable_pt1_t){ .value = 4, .has_value = true };
    label_params.base.style.top = (nullable_pt1_t){ .value = 4, .has_value = true };
    label_params.base.style.width = (nullable_dim_t){ .value = 100, .has_value = true };
    label_params.base.style.height = (nullable_dim_t){ .value = 12, .has_value = true };
    gui_label_init(&ctx->labels[i], &label_params);
    gui_container_add_child(&ctx->tiles[i].base, &ctx->labels[i].base);
}

static code_t __update(display_tester_t *tester) {
    gui_test_context_t *ctx = tester->context;

    try_fail(gui_engine_update(&ctx->gui));
    try_fail(gui_engine_draw(&ctx->gui));

    // if (!scene.is_valid) {
    //     gui_scene_update(&scene);
    //     gui_scene_draw(&scene);
    // } else {
    //     clean_frames++;
    // }
    if (tester->state->test_elapsed >= GUI_TEST_DURATION_SEC) {
        return CODE_COMPLETED;
    } else {
        return CODE_SUCCESS;
    }
}

static void __dispose(display_tester_t *tester) {
    if (tester == NULL || tester->context == NULL) {
        return;
    }
    gui_test_context_t *ctx = tester->context;
    gui_engine_dispose(&ctx->gui);
    FREE(ctx);
}

code_t gui_test_init(display_tester_t *tester) {
    gui_test_context_t *ctx = MALLOC0(sizeof(gui_test_context_t));
    validate_alloc(ctx);
    tester->context = ctx;
    tester->update = __update;
    tester->dispose = __dispose;
    
    try_fail(gui_interface_elements_init(&ctx->elements));
    try_fail(gui_engine_init(&ctx->gui, &ctx->elements.base.base, &tester->state->canvas, &GUI_ENGINE_CONFIG()));
    
    prop_init(&ctx->props[PROP_FPS], &PROP_CONFIG(.name = "fps", .datatype = DATATYPE_STRING, .pvalue = &tester->state->fps, .description = "frames per second"));
    prop_init(&ctx->props[PROP_DPS], &PROP_CONFIG(.name = "dps", .datatype = DATATYPE_STRING, .pvalue = &tester->state->dps, .description = "draws per second"));
    prop_init(&ctx->props[PROP_FRAME_COUNT], &PROP_CONFIG(.name = "frame count", .datatype = DATATYPE_STRING, .pvalue = &tester->state->frame_count, .description = "total frames elapsed"));
    prop_init(&ctx->props[PROP_ELAPSED], &PROP_CONFIG(.name = "elapsed", .datatype = DATATYPE_STRING, .pvalue = &tester->state->test_elapsed, .description = "total seconds elapsed"));
    prop_init(&ctx->props[PROP_DPF], &PROP_CONFIG(.name = "dpf", .datatype = DATATYPE_STRING, .pvalue = &tester->state->dpf, .description = "draws per frame"));
    
    if (tester->state->fill_color == RGB(0, 0, 0)) {
        ctx->theme = GUI_THEME(DARK);
    } else {
        ctx->theme = GUI_THEME(LIGHT);
    }
    
    try_fail(gui_scene_elements_init(&ctx->scene, "gui_test", &ctx->theme));

    ctx->tile_rect = (round_rect2_t){ .r = 3 };
    ctx->tile_rect.rect.br = (pt2_t){.x = tester->state->canvas.surface->rect.br.x, .y = TILE_HEIGHT };

    shape_params_t shape_params = SHAPE_PARAMS();
    nullable32_set(&shape_params.base.base.style.bg_color, bg);
    shape_params.base.base.style.padding = spacing_uniform(1);
    shape_params.base.base.style.margin = spacing_vertical(1);
    nullable16_set(&shape_params.base.base.style.height, TILE_HEIGHT);
    shape_params.base.base.style.border = (gui_border_t){
        .color = fg,
        .placement = BORDER_PLACEMENT_INNER,
        .style = LINE_STYLE_SOLID,
        .size = spacing_uniform(1)
    };

    dim_t bottom = 0;
    shape_t tile_shape = {
        .type = SHAPE_ROUND_RECT,
        .data = &ctx->tile_rect,
        .precision = SHAPE_PRECISION_INT16
    };

    for (int i = 0; i < 4; i++) {
        __add_tile(ctx, i, &shape_params, &tile_shape, &bottom);
    }

    try_fail(gui_engine_set_scene(&ctx->gui, &ctx->scene.base.base));

    return CODE_SUCCESS;
}

#endif
