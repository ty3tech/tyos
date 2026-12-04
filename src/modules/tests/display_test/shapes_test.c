#include "t3/modules/tests/display_test/module.h"
#include "t3/rand.h"
#include "t3/gui/fonts/ascii.h"

#define MAX_DURATION_TICKS TICKS_FROM_SEC(15)
#define MAX_SHAPES 16

color_t __fill_color;
static uint16_t __ishapes;
static char __label_text_buf[32];

typedef struct {
    vector2_t dir;
    float speed;
    color_t fill_color;
    color_t stroke_color;
    shape_t shape;
} shape_context_t;

typedef struct {
    ticks_t last_update;
    ticks_t total_elapsed;
    shape_context_t shapes[MAX_SHAPES];
} shapes_test_context_t;

static code_t __update(display_tester_t *tester) {
    shapes_test_context_t *ctx = tester->context;
    

    ticks_t now = get_ticks();
    ticks_t elapsed_ticks = now - ctx->last_update;
    ctx->last_update = now;
    ctx->total_elapsed += elapsed_ticks;

    if (ctx->total_elapsed >= MAX_DURATION_TICKS) {
        info("shapes_test: completed");
        return CODE_COMPLETED;
    }

    float elapsed = elapsed_ticks / (float)TICKS_PER_SEC;

    canvas_t *canvas = &tester->state->canvas;
    canvas_clear(canvas);

    for (int i = 0; i < MAX_SHAPES; i++) {
        // Update shape positions or properties here
        vector2_t offset = (vector2_t){
            .x = ctx->shapes[i].dir.x * ctx->shapes[i].speed * elapsed,
            .y = ctx->shapes[i].dir.y * ctx->shapes[i].speed * elapsed
        };

        try_fail(shape_offsetf(&ctx->shapes[i].shape, offset));

        vector2_t center = shape_get_centerf(&ctx->shapes[i].shape);
        if (center.x <= 0 || center.x >= 1.0f) {
            ctx->shapes[i].dir.x = -ctx->shapes[i].dir.x;
        }
        if (center.y <= 0 || center.y >= 1.0f) {
            ctx->shapes[i].dir.y = -ctx->shapes[i].dir.y;
        }

        canvas_fill_shapef(canvas, ctx->shapes[i].shape.type, ctx->shapes[i].shape.data, ctx->shapes[i].fill_color);
        canvas_draw_shapef(canvas, ctx->shapes[i].shape.type, ctx->shapes[i].shape.data, ctx->shapes[i].stroke_color, 2);
    }

    return CODE_SUCCESS;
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
        .x = rand_rangef(.1f, .9f),
        .y = rand_rangef(.1f, .9f)
    };
}

vector1_t __rand_size() {
    return (vector1_t)rand_rangef(.05, .2);
}

vector2_t __rand_size2() {
    return (vector2_t){
        .x = __rand_size(),
        .y = __rand_size()
    };
}

code_t __create_shape(display_tester_t *tester, shape_context_t *ctx, int i) {
    if (!ctx) {
        return CODE_INVALID_ARGS;
    }

    bounds2_t bounds = drawing_surface_get_bounds(tester->state->canvas.surface, ANCHOR_TOP_LEFT, true);
    pt2_t center = (pt2_t){
        .x = bounds.pos.x + (bounds.size.width / 2),
        .y = bounds.pos.y + (bounds.size.height / 2)
    };

    shape_type_t type = (shape_type_t)i % SHAPE_TYPE_COUNT;
    switch (type)
    {
        case SHAPE_LINE:
            line2f_t *line = MALLOC0(sizeof(line2f_t));
            validate_alloc(line);
            line->start = __rand_pt2();
            line->end = vector2_add2(line->start, __rand_size2());
            ctx->shape.data = line;
            break;
        case SHAPE_SQUARE:
            square2f_t *square = MALLOC0(sizeof(square2f_t));
            validate_alloc(square);
            square->center = __rand_pt2();
            square->size = __rand_size();
            ctx->shape.data = square;
            break;
        case SHAPE_RECT:
            rect2f_t *rect = MALLOC0(sizeof(rect2f_t));
            validate_alloc(rect);
            rect->tl = __rand_pt2();
            rect->br = vector2_add2(rect->tl, __rand_size2());
            ctx->shape.data = rect;
            break;
        case SHAPE_ROUND_RECT:
            round_rect2f_t *round_rect = MALLOC0(sizeof(round_rect2f_t));
            validate_alloc(round_rect);
            round_rect->rect.tl = __rand_pt2();
            round_rect->rect.br = vector2_add2(round_rect->rect.tl, __rand_size2());
            round_rect->r = rand_rangef(.01, .1);
            ctx->shape.data = round_rect;
            break;
        case SHAPE_CIRCLE:
            circle2f_t *circle = MALLOC0(sizeof(circle2f_t));
            validate_alloc(circle);
            circle->center = __rand_pt2();
            circle->radius = __rand_size() / 2;
            ctx->shape.data = circle;
            break;
        case SHAPE_ELLIPSE:
            ellipse2f_t *ellipse = MALLOC0(sizeof(ellipse2f_t));
            validate_alloc(ellipse);
            ellipse->center = __rand_pt2();
            ellipse->radius = vector2_div1(__rand_size2(), 2);
            ctx->shape.data = ellipse;
            break;
        case SHAPE_TRIANGLE:
            triangle2f_t *triangle = MALLOC0(sizeof(triangle2f_t));
            validate_alloc(triangle);
            triangle->p0 = __rand_pt2();
            triangle->p1 = vector2_add2(triangle->p0, __rand_size2());
            triangle->p2 = vector2_add2(triangle->p1, __rand_size2());
            ctx->shape.data = triangle;
            break;
        case SHAPE_POLYGON:
            polygon2f_t *polygon = MALLOC0(sizeof(polygon2f_t));
            validate_alloc(polygon);
            polygon->pt_count = rand_range8(3, 10);
            polygon->pts = MALLOC0(sizeof(vector2_t) * polygon->pt_count);
            validate_alloc(polygon->pts);
            polygon->pts[0] = __rand_pt2();
            for (len_t i = 1; i < polygon->pt_count; i++) {
                polygon->pts[i] = vector2_add2(polygon->pts[i - 1], __rand_size2());
            }
            ctx->shape.data = polygon;
            break;
        case SHAPE_BOUNDS:
            bounds2f_t *bounds = MALLOC0(sizeof(bounds2f_t));
            validate_alloc(bounds);
            bounds->pos = __rand_pt2();
            bounds->size = __rand_size2();
            bounds->anchor = ANCHOR_TOP_LEFT;
            ctx->shape.data = bounds;
            break;
        
        default:
            return error(CODE_INVALID_DATA, "Unsupported shape type: %d", type);
    }
    ctx->shape.type = type;
    ctx->shape.precision = SHAPE_PRECISION_FLOAT32;

    bitdepth_t bd = color_mode_bitdepth(display_get_color_mode(tester->state->mgd_display->display));
    
    if (bd == BITDEPTH_1) {
        ctx->fill_color = (rand_bool() ? GRAYSCALE(255) : GRAYSCALE(0));
        ctx->stroke_color = ctx->fill_color > 0 ? GRAYSCALE(0) : GRAYSCALE(255);
    } else {
        ctx->fill_color = color_random();
        ctx->stroke_color = color_random();
    }
    ctx->speed = rand_rangef(.01f, .8f);
    ctx->dir.x = rand_rangef(-1.0f, 1.0f);
    ctx->dir.y = rand_rangef(-1.0f, 1.0f);
    ctx->dir = vector2_norm(ctx->dir);

    bounds2f_t b = shape_get_boundsf(&ctx->shape);

    info("shape_test: created shape type: %s with bounds: (x=%f, y=%f, w=%f, h=%f), dir: (x=%f, y=%f), and speed: %f", 
        SHAPE_NAME(ctx->shape.type), b.pos.x, b.pos.y, b.size.x, b.size.y, ctx->dir.x, ctx->dir.y, ctx->speed);

    return CODE_SUCCESS;
}

void shape_test_dispose(display_tester_t *tester) {
    if (tester == NULL || tester->context == NULL) {
        return;
    }
    shapes_test_context_t *ctx = (shapes_test_context_t *)tester->context;
    for (int i = 0; i < MAX_SHAPES; i++) {
        if (ctx->shapes[i].shape.data != NULL) {
            FREE(ctx->shapes[i].shape.data);
            ctx->shapes[i].shape.data = NULL;
        }
    }

    FREE(tester->context);
}

code_t shapes_test_init(display_tester_t *tester) {
    shapes_test_context_t *ctx = MALLOC0(sizeof(shapes_test_context_t));
    validate_alloc(ctx);

    tester->update = __update;
    tester->dispose = shape_test_dispose;
    tester->context = ctx;
    tester->state->canvas.fmode = CANVASF_MODE_REL;

    for (int i = 0; i < MAX_SHAPES; i++) {
        __create_shape(tester, &ctx->shapes[i], i);
    }
    
    ctx->last_update = get_ticks();
    ctx->total_elapsed = 0;
    
    return CODE_SUCCESS;
}