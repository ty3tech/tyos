#include "t3/modules/tests/display_test/module.h"

#include "t3/gui/elements.h"
#include "t3/props.h"

#define TILE_HEIGHT 15

prop_t fps_prop;
prop_t dps_prop;
prop_t frames_prop;
prop_t elapsed_prop;
prop_t props[4];

static gui_scene_t scene;
static gui_label_t label1;
static gui_label_t label2;
static gui_shape_t tile1;
static gui_label_t labels[4];
static gui_shape_t tiles[4];


round_rect2_t tile_rect = {
    .r = 3
};
// shape_t tile_shape = {
//     .type = SHAPE_ROUND_RECT,
//     .data = &tile_rect
// };

color_t bg = {
    .color32 = 0x00000000
};

color_t fg = {
    .color32 = 0xffffffff
};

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

static void __add_tile(len_t i, shape_params_t *shape_params, shape_t *tile_shape, dim_t *bottom) {
    gui_shape_t *tile = &tiles[i];
    shape_copy(tile_shape, &shape_params->shape);
    round_rect2_t *rrect = (round_rect2_t *)shape_params->shape.data;
    rrect->rect.tl.y = *bottom + (i > 0 ? 1 : 0);
    rrect->rect.br.y = rrect->rect.tl.y + TILE_HEIGHT;
    gui_shape_init(tile, shape_params);
    gui_container_add_child(&scene.root, &tile->base.base);
    *bottom = rrect->rect.br.y;

    label_params_t label_params = label_params_def;
    label_params.text_prop = &props[i];
    label_params.base.bounds = bounds2(4, 4, 100, 12, ANCHOR_TOP_LEFT);
    gui_label_init(&labels[i], &label_params);
    gui_container_add_child(&tiles[i].base, &labels[i].base);
}

void gui_test_init() {
    prop_init(&props[0], "fps", DATATYPE_FLOAT32, &fps, __get_fps, NULL, "frames per second");
    prop_init(&props[1], "dps", DATATYPE_FLOAT32, &dps, __get_dps, NULL, "draws per second");
    prop_init(&props[2], "frames", DATATYPE_FLOAT32, &frame_count, __get_frames, NULL, "total frames elapsed");
    prop_init(&props[3], "elapsed", DATATYPE_FLOAT32, &elapsed_total, __get_elapsed, NULL, "total seconds elapsed");
    
    gui_scene_init(&scene, &canvas, &sys.clk);

    tile_rect.rect.br = (pt2_t){.x = canvas.surface->rect.br.x, .y = 0 };

    shape_params_t shape_params = shape_params_def;
    shape_params.base.base.bg_color = &bg;
    shape_params.base.base.border = &(gui_border_t){
        .color = fg,
        .placement = BORDER_PLACEMENT_INNER,
        .style = BORDER_STYLE_SOLID,
        .size = spacing_uniform(1)
    };

    dim_t bottom = 0;
    shape_t tile_shape = {
        .type = SHAPE_ROUND_RECT,
        .data = &tile_rect
    };

    for (int i = 0; i < 4; i++) {
        __add_tile(i, &shape_params, &tile_shape, &bottom);
    }

    
    // label_params_t label_params = label_params_def;
    // label_params.text_prop = &fps_prop;
    // label_params.base.x = 4;
    // label_params.base.y = 4;
    // label_params.base.w = 100;
    // label_params.base.h = 12;
    // gui_label_init(&label1, &label_params);
    // gui_container_add_child(&tiles[0].base, &label1.base);
}

void gui_test_update() {
    gui_scene_update(&scene);
    gui_scene_draw(&scene);
}
