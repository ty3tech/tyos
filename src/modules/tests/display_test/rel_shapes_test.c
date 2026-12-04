// Relative shapes test: draws with the canvas's floating-point functions (canvas_*f) in
// relative mode, where every coordinate is a fraction of the surface. Nothing in this
// file knows the display's size, so the same pictures come out on any display.
//
// It has two parts:
//
//   1. LAYOUT   a fixed picture, held for a few seconds, that shows whether the scaling
//               is right:
//                 - four coloured tiles of 0.5 x 0.5 that cover the whole surface. A gap
//                   or an overlap between them is a rounding bug.
//                 - a white one-pixel frame at 0,0 size 1,1: the edge of the surface.
//                 - a white circle of radius 0.5 in the centre. It should be round and
//                   touch the two long edges.
//                 - a white ellipse outline touching the middle of all four edges, and a
//                   small filled one in the centre, the same shape as the surface.
//                 - both diagonals, corner to corner.
//   2. RANDOM   random shapes of every type through canvas_draw_shapef and
//               canvas_fill_shapef, a few per frame, clearing every so often.

#include "t3/modules/tests/display_test/module.h"
#include "t3/rand.h"


#if OS_CAPS(CORE_MATH2DF)

#define LAYOUT_HOLD_S 3.0
#define RANDOM_FRAMES 300
#define SHAPES_PER_FRAME 3
#define FRAMES_PER_CLEAR 100
#define MAX_POLY_PTS 6

typedef struct {
    bool layout_drawn;
    float layout_elapsed;
    int frame;
    int shapes_drawn;
} rel_shapes_test_context_t;

static void __draw_layout(canvas_t *canvas) {
    color_t white = RGB(255, 255, 255);
    bitdepth_t bd = color_mode_bitdepth(canvas->surface->color_mode);

    if (bd > BITDEPTH_1) {
        canvas_fill_rectf(canvas, 0.0f, 0.0f, 0.5f, 0.5f, RGB(160, 0, 0));
        canvas_fill_rectf(canvas, 0.5f, 0.0f, 0.5f, 0.5f, RGB(0, 160, 0));
        canvas_fill_rectf(canvas, 0.0f, 0.5f, 0.5f, 0.5f, RGB(0, 0, 160));
        canvas_fill_rectf(canvas, 0.5f, 0.5f, 0.5f, 0.5f, RGB(160, 160, 0));
        canvas_fill_ellipsef(canvas, 0.5f, 0.5f, 0.1f, 0.1f, white);
    }

    canvas_draw_rectf(canvas, 0.0f, 0.0f, 1.0f, 1.0f, white, 1);
    canvas_draw_circlef(canvas, 0.5f, 0.5f, 0.5f, white, 1);
    // radii of half the surface each way: touches the middle of all four edges
    canvas_draw_ellipsef(canvas, 0.5f, 0.5f, 0.5f, 0.5f, white, 1);
    canvas_draw_linef(canvas, 0.0f, 0.0f, 1.0f, 1.0f, white, 1);
    canvas_draw_linef(canvas, 0.0f, 1.0f, 1.0f, 0.0f, white, 1);
}

static vector2_t __rand_pt(void) {
    // a little way past the edges, so that clipping gets used too
    return (vector2_t){ .x = rand_rangef(-0.1f, 1.1f), .y = rand_rangef(-0.1f, 1.1f) };
}

static void __draw_random_shape(canvas_t *canvas) {
    bitdepth_t bd = color_mode_bitdepth(canvas->surface->color_mode);
    color_t color = bd > BITDEPTH_1 ? color_random() : GRAYSCALE(255);
    bool fill = bd > BITDEPTH_1 ?(randu8() & 1) != 0 : false;
    dim_t thickness = 1;

    // one of each float shape. only the one for `type` is filled in and drawn.
    line2f_t line;
    square2f_t square;
    rect2f_t rect;
    round_rect2f_t rrect;
    circle2f_t circle;
    ellipse2f_t ellipse;
    triangle2f_t triangle;
    bounds2f_t bounds;
    vector2_t poly_pts[MAX_POLY_PTS];
    polygon2f_t polygon;
    void *shape = NULL;

    vector2_t pos = __rand_pt();
    vector2_t size = { .x = rand_rangef(0.05f, 0.5f), .y = rand_rangef(0.05f, 0.5f) };

    shape_type_t type = (shape_type_t)rand_rangeu8(0, SHAPE_TYPE_COUNT - 1);
    switch (type) {
        case SHAPE_LINE:
            line = (line2f_t){ .start = pos, .end = __rand_pt() };
            shape = &line;
            fill = false;
            break;
        case SHAPE_SQUARE:
            square = (square2f_t){ .center = pos, .size = size.x };
            shape = &square;
            break;
        case SHAPE_RECT:
            rect = (rect2f_t){ .tl = pos, .br = vector2_add2(pos, size) };
            shape = &rect;
            break;
        case SHAPE_ROUND_RECT:
            rrect = (round_rect2f_t){ .rect = { .tl = pos, .br = vector2_add2(pos, size) }, .r = rand_rangef(0.01f, 0.05f) };
            shape = &rrect;
            break;
        case SHAPE_CIRCLE:
            circle = (circle2f_t){ .center = pos, .radius = size.x * 0.5f };
            shape = &circle;
            break;
        case SHAPE_TRIANGLE:
            triangle = (triangle2f_t){ .p0 = pos, .p1 = __rand_pt(), .p2 = __rand_pt() };
            shape = &triangle;
            break;
        case SHAPE_POLYGON:
            polygon.pt_count = rand_rangeu8(3, MAX_POLY_PTS);
            polygon.pts = poly_pts;
            for (len_t i = 0; i < polygon.pt_count; i++) {
                poly_pts[i] = __rand_pt();
            }
            shape = &polygon;
            break;
        case SHAPE_BOUNDS:
            bounds = (bounds2f_t){ .pos = pos, .size = size, .anchor = ANCHOR_TOP_LEFT };
            shape = &bounds;
            break;
        case SHAPE_ELLIPSE:
            ellipse = (ellipse2f_t){ .center = pos, .radius = vector2_mul1(size, 0.5f) };
            shape = &ellipse;
            thickness = rand_rangeu8(1, 4);
            break;
        default:
            return;
    }

    if (fill) {
        canvas_fill_shapef(canvas, type, shape, color);
    } else {
        canvas_draw_shapef(canvas, type, shape, color, thickness);
    }
}

static code_t __update(display_tester_t *tester) {
    rel_shapes_test_context_t *ctx = (rel_shapes_test_context_t *)tester->context;
    canvas_t *canvas = &tester->state->canvas;

    if (tester->state->test_elapsed < LAYOUT_HOLD_S) {
        if (!ctx->layout_drawn) {
            info("rel_shapes: starting layout picture for %d s", (int)LAYOUT_HOLD_S);
            ctx->layout_drawn = true;
        }

        // fixed shapes layout phase
        canvas_fill(canvas, tester->state->fill_color);
        __draw_layout(canvas);
    } else {
        // random shapes drawing phase
        if (ctx->frame % FRAMES_PER_CLEAR == 0) {
            canvas_fill(canvas, tester->state->fill_color);
        }

        for (int i = 0; i < SHAPES_PER_FRAME; i++) {
            __draw_random_shape(canvas);
            ctx->shapes_drawn++;
        }

        ctx->frame++;
        if (ctx->frame >= RANDOM_FRAMES) {
            info("rel_shapes: completed, %d shapes drawn", ctx->shapes_drawn);
            // nothing after this: the handler frees the context and starts the next test
            return CODE_COMPLETED;
        }
    }

    return CODE_SUCCESS;
}

static void __dispose(display_tester_t *tester) {
    if (tester == NULL || tester->context == NULL) {
        return;
    }
    FREE(tester->context);
}

code_t rel_shapes_test_init(display_tester_t *tester) {
    rel_shapes_test_context_t *ctx = MALLOC0(sizeof(rel_shapes_test_context_t));
    validate_alloc(ctx);

    tester->context = ctx;
    tester->update = __update;
    tester->dispose = __dispose;

    canvas_set_fmode(&tester->state->canvas, CANVASF_MODE_REL);

    return CODE_SUCCESS;
}

#else

code_t rel_shapes_test_init(display_tester_t *tester) {
    return error(CODE_UNSUPPORTED, "rel_shapes test needs CORE_MATH2DF");
}

#endif
