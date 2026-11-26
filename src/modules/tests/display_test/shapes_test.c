#include "t3/modules/tests/display_test/module.h"
#include "t3/rand.h"
#include "t3/gui/fonts/ascii.h"


#define SHAPES_PROF_GRP "SHAPES_TEST"
#define MAX_ITERATIONS 100
#define MAX_SHAPES 16

color_t __fill_color;
static uint16_t __ishapes;
static char __label_text_buf[32];

typedef struct {
    uint16_t ishapes;
    char label_text_buf[32];
    shape_t shapes[MAX_SHAPES];
    color_t fill_colors[MAX_SHAPES];
    color_t stroke_colors[MAX_SHAPES];
} shapes_test_context_t;

void shape_test_update(display_tester_t *tester) {
    shapes_test_context_t *ctx = tester->context;
    canvas_t *canvas = &tester->state->canvas;
    canvas_clear(canvas);

    info("SHAPES_TEST: ishapes=%d", ctx->ishapes);

    // pt1_t x = rand_len(0, 100);
    // pt1_t y = rand_len(0, 100);
    dim_t w = rand_len(2, 30);
    dim_t h = rand_len(2, 30);
    // color_t c = color16(randu16());

    dim_t sw = rect2_width(&canvas->surface->rect);
    pt1_t mx = sw / 2;
    dim_t sh = rect2_height(&canvas->surface->rect);
    pt1_t my = sh / 2;

    PROF_BEGIN(fill_rect1, SHAPES_PROF_GRP);
    // rect red - top left moving right
    w = 20;
    h = 12;
    canvas_fill_rect(canvas, 
        0 + ctx->ishapes, 
        0, 
        w, h, RGB(255, 0, 0));
    PROF_END();

    // rect blue - top right moving down/left
    PROF_BEGIN(fill_rect2, SHAPES_PROF_GRP);
    w = 10;
    h = 30;
    canvas_fill_rect(canvas, 
        sw - w - ctx->ishapes, 
        0 + ctx->ishapes, 
        w, h, RGB(0, 255, 0));
        PROF_END();

    // circle - bottom left moving right
    PROF_BEGIN(fill_circle, SHAPES_PROF_GRP);
    dim_t r = 10;
    canvas_fill_circle(canvas, 
        0 + (r / 2) + ctx->ishapes, 
        sh - (r / 2), 
        r, RGB(0, 255, 0));
        PROF_END();
    
    // triangle - center moving left
    w = 20;
    h = 40;
    PROF_BEGIN(fill_triangle, SHAPES_PROF_GRP);
    canvas_fill_triangle(canvas, 
        mx - ctx->ishapes, my - (h / 2), 
        mx - (w / 2) - ctx->ishapes, my + (h / 2), 
        mx + (w / 2) - ctx->ishapes, my + (h / 2), 
        RGB(255, 0, 255));
        PROF_END();

    PROF_BEGIN(draw_triangle, SHAPES_PROF_GRP);
    canvas_draw_triangle(canvas, 
        mx, my - (h / 2), 
        mx - (w / 2), my + (h / 2), 
        mx + (w / 2), my + (h / 2), 
        RGB(255, 0, 255), 3);
        PROF_END();

    PROF_BEGIN(fill_round_rect, SHAPES_PROF_GRP);
    // round_rect - bottom right moving up/left
    canvas_fill_round_rect(canvas, sw - 40 - ctx->ishapes,   
        sh - 40 - ctx->ishapes, 
        40, 40, 8, RGB(0, 255, 255));
    PROF_END();

    // canvas_draw_rect(&canvas, sw - 40 - __ishapes,   
    //     sh - 40 - __ishapes, 
    //     40, 40, RGB(255, 0, 0));

    // if (ctx->ishapes > rect2_height(&canvas->surface->rect)) {
    //     ctx->ishapes = 0;
    // }

    ctx->ishapes++;

    PROF_BEGIN(draw_text, SHAPES_PROF_GRP);
    snprintf(__label_text_buf, sizeof(__label_text_buf), "FPS: %.2f  DPS: %.2f", fps, dps);
    canvas_draw_text(canvas, 0, 0, __label_text_buf, GRAYSCALE(255), NULL, &ascii_font, 1, NULL);
    PROF_END();

    if (tester->state->mgd_display->frame_buf != NULL) {
        try(frame_buf_write_to_display(tester->state->mgd_display->frame_buf, tester->state->mgd_display->display));
    }

    if (ctx->ishapes >= MAX_ITERATIONS) {
        info("px_flood: completed");
        event_emit(&tester->on_completed, tester, NULL);
    }
}

static void __test_rotation(display_tester_t *tester) {
    if (!display_test_mod.display.can_rotate(&display_test_mod.display)) {
        error(CODE_UNSUPPORTED, "display driver %s does not support rotation", debug_name_get(display_test_mod.display.driver));
        return;
    }

    canvas_fill(&tester->state->canvas, tester->state->fill_color); 

    color_t colors[4] = {
        RGB(255, 0, 0), // red
        RGB(0, 255, 0), // green
        RGB(0, 0, 255), // blue
        RGB(255, 0, 255) // purple?
    };
    int r = 0;
    color_t color;

    for (int r = 0; r < 4; r++) {
        debug("rotation %d", r);
        color = colors[r];
        display_test_mod.display.set_rotation(&display_test_mod.display, r);
        // st7735_set_rotation(&st7735, r);
        
        for (int y = 0; y < rect2_height(&display_test_mod.display.surface.rect); y++) {
            for (int x = 0; x < rect2_width(&display_test_mod.display.surface.rect); x++) {
                canvas_draw_px(&tester->state->canvas, x, y, color);
                sleep_us(100);
            }
        }
    }
}

vector2_t __rand_pt2() {
    return (vector2_t){
        .x = randf(),
        .y = randf()
    };
}

vector1_t __rand_size() {
    return (vector1_t)rand_rangef(.1, .4);
}

vector2_t __rand_size2() {
    return (vector2_t){
        .x = __rand_size(),
        .y = __rand_size()
    };
}

code_t __create_shape(display_tester_t *tester, shape_t *shape) {
    if (!shape) {
        return CODE_INVALID_ARGS;
    }

    bounds2_t bounds = drawing_surface_get_bounds(tester->state->canvas.surface, ANCHOR_TOP_LEFT, true);
    
    shape_type_t type = rand_range8(0, SHAPE_TYPE_COUNT - 1);
    switch (type)
    {
        case SHAPE_LINE:
            line2f_t *line = MALLOC0(sizeof(line2f_t));
            validate_alloc(line);
            line->start = __rand_pt2();
            line->end = __rand_pt2();
            shape->data = line;
            break;
        case SHAPE_SQUARE:
            square2f_t *square = MALLOC0(sizeof(square2f_t));
            validate_alloc(square);
            square->center = __rand_pt2();
            square->size = __rand_size();
            shape->data = square;
            break;
        case SHAPE_RECT:
            rect2f_t *rect = MALLOC0(sizeof(rect2f_t));
            validate_alloc(rect);
            rect->tl = __rand_pt2();
            rect->br = vector2_add2(rect->tl, __rand_size2());
            shape->data = rect;
            break;
        case SHAPE_ROUND_RECT:
            round_rect2f_t *round_rect = MALLOC0(sizeof(round_rect2f_t));
            validate_alloc(round_rect);
            round_rect->rect.tl = __rand_pt2();
            round_rect->rect.br = vector2_add2(round_rect->rect.tl, __rand_size2());
            round_rect->r = rand_rangef(.01, .1);
            shape->data = round_rect;
            break;
        case SHAPE_CIRCLE:
            circle2f_t *circle = MALLOC0(sizeof(circle2f_t));
            validate_alloc(circle);
            circle->center = __rand_pt2();
            circle->radius = __rand_size();
            shape->data = circle;
            break;
        case SHAPE_ELLIPSE:
            ellipse2f_t *ellipse = MALLOC0(sizeof(ellipse2f_t));
            validate_alloc(ellipse);
            ellipse->center = __rand_pt2();
            ellipse->radius = __rand_size2();
            shape->data = ellipse;
            break;
        case SHAPE_TRIANGLE:
            triangle2f_t *triangle = MALLOC0(sizeof(triangle2f_t));
            validate_alloc(triangle);
            triangle->p0 = __rand_pt2();
            triangle->p1 = __rand_pt2();
            triangle->p2 = __rand_pt2();
            shape->data = triangle;
            break;
        case SHAPE_POLYGON:
            polygon2f_t *polygon = MALLOC0(sizeof(polygon2f_t));
            validate_alloc(polygon);
            polygon->pt_count = rand_range8(3, 10);
            polygon->pts = MALLOC0(sizeof(vector2_t) * polygon->pt_count);
            validate_alloc(polygon->pts);
            for (len_t i = 0; i < polygon->pt_count; i++) {
                polygon->pts[i] = __rand_pt2();
            }
            shape->data = polygon;
            break;
        case SHAPE_BOUNDS:
            bounds2f_t *bounds = MALLOC0(sizeof(bounds2f_t));
            validate_alloc(bounds);
            bounds->pos = __rand_pt2();
            bounds->size = __rand_size2();
            bounds->anchor = ANCHOR_TOP_LEFT;
            shape->data = bounds;
            break;
        
        default:
            return error(CODE_INVALID_DATA, "Unsupported shape type: %d", type);
    }
    shape->type = type;
    shape->precision = SHAPE_PRECISION_FLOAT32;
    return CODE_SUCCESS;
}

void shape_test_dispose(display_tester_t *tester) {
    if (tester->context) {
        FREE(tester->context);
    }
}

code_t shapes_test_init(display_tester_t *tester) {
#if OS_CAPS(CORE_PERF)
    perf_group_set_auto_print(SHAPES_PROF_GRP, time_convert(5, TIME_PREC_S, TIME_PREC_TICKS));
#endif

    shapes_test_context_t *ctx = MALLOC0(sizeof(shapes_test_context_t));
    validate_alloc(ctx);

    tester->update = shape_test_update;
    tester->dispose = shape_test_dispose;
    tester->context = ctx;

    for (int i = 0; i < MAX_SHAPES; i++) {
        __create_shape(tester, &ctx->shapes[i]);
    }
    
    return CODE_SUCCESS;
}