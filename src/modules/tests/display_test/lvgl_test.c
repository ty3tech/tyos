#include "t3/modules/tests/display_test/module.h"
#include "t3/gui/t3_lvgl.h"
#include "t3/time.h"


#define SCENE_DURATION_SEC 5.0

typedef struct {
    lvgl_scene_t base;
    lv_obj_t *label1;
} lvgl_test_scene1_t;

typedef struct {
    lvgl_scene_t base;
    lv_obj_t *chart;
} lvgl_test_scene2_t;

typedef struct {
    gui_engine_t engine;
    gui_theme_t theme;
    lvgl_interface_t interface;
    lvgl_managed_display_t *lv_display;
    uint8_t bufs_allocd;
    index_t scene_index;
    lvgl_test_scene1_t *scene1;
    lvgl_test_scene2_t *scene2;
} lvgl_test_context_t;

static void draw_event_cb(lv_event_t * e) {
    lv_draw_dsc_t *draw_task = lv_event_get_draw_dsc(e);
    if(draw_task->part != LV_PART_INDICATOR) return;
    lv_obj_t *obj = lv_event_get_target_obj(e);
    lv_chart_series_t *ser = lv_chart_get_series_next(obj, NULL);
    lv_draw_fill_dsc_t *fill_draw_dsc = NULL;

    if(draw_task->part == LV_PART_ITEMS && lv_draw_dsc_get_type(draw_task) == LV_DRAW_DSC_TYPE_FILL) {
        fill_draw_dsc = lv_draw_dsc_get_fill_dsc(draw_task);
        fill_draw_dsc->color = lv_color_hex(0xff0000);
    }
    
    if(fill_draw_dsc == NULL) return;

    uint32_t cnt = lv_chart_get_point_count(obj);

    /*Make older value more transparent*/
    fill_draw_dsc->opa = (lv_opa_t)((LV_OPA_COVER * draw_task->id2) / (cnt - 1));

    /*Make smaller values blue, higher values red*/
    int32_t *x_array = lv_chart_get_series_x_array(obj, ser);
    int32_t *y_array = lv_chart_get_series_y_array(obj, ser);
    /*dsc->id is the tells drawing order, but we need the ID of the point being drawn.*/
    uint32_t start_point = lv_chart_get_x_start_point(obj, ser);
    uint32_t p_act = (start_point + draw_task->id2) % cnt; /*Consider start point to get the index of the array*/
    lv_opa_t x_opa = (lv_opa_t)((x_array[p_act] * LV_OPA_50) / 200);
    lv_opa_t y_opa = (lv_opa_t)((y_array[p_act] * LV_OPA_50) / 1000);

    fill_draw_dsc->color = lv_color_mix(lv_palette_main(LV_PALETTE_RED),
                                        lv_palette_main(LV_PALETTE_BLUE),
                                        x_opa + y_opa);
}

static void add_data(lv_timer_t * timer) {
    lvgl_test_context_t *ctx = lv_timer_get_user_data(timer);
    lv_obj_t *chart = ctx->scene2->chart;
    lv_chart_set_next_value2(chart, lv_chart_get_series_next(chart, NULL), (int32_t)lv_rand(0, 200),
                            (int32_t)lv_rand(0, 1000));
}

static code_t __setup_scene2(display_tester_t *tester) {
    lvgl_test_context_t *ctx = tester->context;
    validate_not_null(ctx);

    ctx->scene2 = MALLOC0(sizeof(lvgl_test_scene2_t));
    validate_alloc(ctx->scene2);

    lvgl_scene_config_t scene_cfg = LVGL_SCENE_CONFIG(.theme = &ctx->theme);
    try_fail(lvgl_scene_init(&ctx->scene2->base, &ctx->interface, "LVGL Test Scene 2", &scene_cfg));

    lv_obj_t *screen = ctx->scene2->base.screen;

    lv_obj_set_style_bg_color(screen, lvgl_color(tester->state->fill_color), LV_PART_MAIN);
    ctx->scene2->chart = lv_chart_create(screen);
    lv_obj_t *chart = ctx->scene2->chart;
    lv_obj_set_size(chart, 200, 150);
    lv_obj_align(chart, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_event_cb(chart, draw_event_cb, LV_EVENT_DRAW_DSC_BEGIN, NULL);
    lv_obj_set_send_draw_task_events(chart, true);
    lv_obj_set_style_line_width(chart, 0, LV_PART_ITEMS);   /*Remove the lines*/

    lv_chart_set_type(chart, LV_CHART_TYPE_SCATTER);

    lv_chart_set_axis_range(chart, LV_CHART_AXIS_PRIMARY_X, 0, 200);
    lv_chart_set_axis_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 1000);

    lv_chart_set_point_count(chart, 50);

    lv_chart_series_t * ser = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_RED), LV_CHART_AXIS_PRIMARY_Y);
    uint32_t i;
    for(i = 0; i < 50; i++) {
        lv_chart_set_next_value2(chart, ser, (int32_t)lv_rand(0, 200), (int32_t)lv_rand(0, 1000));
    }

    lv_timer_create(add_data, 100, ctx);

    return CODE_SUCCESS;
}

static code_t __setup_scene1(display_tester_t *tester) {
    lvgl_test_context_t *ctx = tester->context;
    validate_not_null(ctx);

    ctx->scene1 = MALLOC0(sizeof(lvgl_test_scene1_t));
    validate_alloc(ctx->scene1);

    lvgl_scene_config_t scene_cfg = LVGL_SCENE_CONFIG(.theme = &ctx->theme);
    try_fail(lvgl_scene_init(&ctx->scene1->base, &ctx->interface, "LVGL Test Scene 1", &scene_cfg));

    lv_obj_t *screen = ctx->scene1->base.screen;
    
    /*Change the active screen's background color*/
    lv_obj_set_style_bg_color(screen, lvgl_color(RGB(60, 10, 60)), LV_PART_MAIN);

    /*Create a white label, set its text and align it to the center*/
    ctx->scene1->label1 = lv_label_create(screen);
    
    lv_label_set_text(ctx->scene1->label1, "Hello LVGL!");
    lv_obj_set_style_text_font(ctx->scene1->label1, &lv_font_montserrat_14 , LV_PART_MAIN);
    lv_obj_set_style_text_color(ctx->scene1->label1, lvgl_color(tester->state->stroke_color), LV_PART_MAIN);
    lv_obj_align(ctx->scene1->label1, LV_ALIGN_CENTER, 0, 0);

    return CODE_SUCCESS;
}

static code_t __update(display_tester_t *tester) {
    validate_not_null(tester, tester->context);
    lvgl_test_context_t *ctx = tester->context;
    if (ctx->scene_index < 0) {
        return CODE_COMPLETED;
    }

    int new_index = tester->state->test_elapsed / SCENE_DURATION_SEC;
    
    if (new_index != ctx->scene_index) {
        ctx->scene_index = new_index;

        if (new_index == 1) {
            // gui_engine_set_scene(&ctx->engine, NULL);
            // FREE(ctx->scene1);
            // ctx->scene1 = NULL;
            __setup_scene2(tester);
            gui_engine_set_scene(&ctx->engine, &ctx->scene2->base.base.base);
        } else if (new_index >= 2) {
            // gui_engine_set_scene(&ctx->engine, NULL);
            // FREE(ctx->scene2);
            // ctx->scene2 = NULL;
            ctx->scene_index = -1;
            return CODE_COMPLETED;
        }
    }

    try_fail_seq(
        gui_engine_update(&ctx->engine),
        gui_engine_draw(&ctx->engine));

    return CODE_SUCCESS;
}

static void __dispose(display_tester_t *tester) {
    if (!tester || !tester->context) return;
    lvgl_test_context_t *ctx = tester->context;
    
    if (ctx->scene1 != NULL) {
        gui_scene_dispose(&ctx->scene1->base.base.base);
        FREE(ctx->scene1);
        ctx->scene1 = NULL;
    }
    if (ctx->scene2 != NULL) {
        gui_scene_dispose(&ctx->scene2->base.base.base);
        FREE(ctx->scene2);
        ctx->scene2 = NULL;
    }

    gui_engine_dispose(&ctx->engine);
    
    FREE(ctx);
}


code_t lvgl_test_init(display_tester_t *tester) {
    lvgl_test_context_t *ctx = MALLOC0(sizeof(lvgl_test_context_t));
    validate_alloc(ctx);
    tester->context = ctx;
    tester->dispose = __dispose;
    tester->update = __update;

    if (tester->state->fill_color == RGB(0, 0, 0)) {
        ctx->theme = GUI_THEME(DARK);
    } else {
        ctx->theme = GUI_THEME(LIGHT);
    }

    try_fail(lvgl_init(&ctx->interface));

    if (tester->state->mgd_display->frame_buf != NULL) {
        try_fail(lvgl_display_create(&ctx->interface, &tester->state->mgd_display->frame_buf->surface, NULL, &ctx->lv_display));
    } else {
        try_fail(lvgl_display_create(&ctx->interface, &tester->state->mgd_display->display->surface, NULL, &ctx->lv_display)); 
    }

    gui_engine_config_t engine_cfg = GUI_ENGINE_CONFIG();
    ctx->scene_index = 0;
    try_fail(gui_engine_init(&ctx->engine, &ctx->interface.base.base, &tester->state->canvas, &engine_cfg));
    try_fail(__setup_scene1(tester));
    try_fail(gui_engine_set_scene(&ctx->engine, &ctx->scene1->base.base.base));
    
    return CODE_SUCCESS;
}