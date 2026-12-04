#include "t3/modules/tests/display_test/module.h"
#include "t3/rand.h"


#define MAX_COLORS 32
#define MAX_ITERATIONS 10


typedef struct {
    int icolor;
    int iteration;
    // how many entries of colors are filled in: 2 on a 1-bit display, MAX_COLORS otherwise
    int color_count;
    color_t colors[MAX_COLORS];
    drawing_surface_t *revert_surface;
} flash_fill_test_context_t;

static code_t __update(display_tester_t *tester) {
    flash_fill_test_context_t *ctx = (flash_fill_test_context_t *)tester->context;

    if (ctx->iteration % 10000 == 0) {
        info("flash: filling canvas with color index %d: 0x%08x", ctx->icolor, ctx->colors[ctx->icolor]);
    }
    
    canvas_fill(&tester->state->canvas, ctx->colors[ctx->icolor]);

    ctx->icolor++;
    if (ctx->icolor >= ctx->color_count) {
        ctx->icolor = 0;
        ctx->iteration++;
        if (ctx->iteration >= MAX_ITERATIONS) {
            info("flash test: completed");
            return CODE_COMPLETED;
        } else {
            info("flash test: starting iteration %d", ctx->iteration);
        }
    }

    return CODE_SUCCESS;
}

static void __dispose(display_tester_t *tester) {
    if (tester == NULL || tester->context == NULL) {
        return;
    }
    flash_fill_test_context_t *ctx = (flash_fill_test_context_t *)tester->context;
    // restore the original surface in case it was changed
    if (ctx->revert_surface != NULL) {
        canvas_set_surface(&tester->state->canvas, ctx->revert_surface);
    }

    FREE(tester->context);
}

code_t flash_fill_test_init(display_tester_t *tester) {
    tester->update = __update;
    tester->dispose = __dispose;

    flash_fill_test_context_t *ctx = MALLOC0(sizeof(flash_fill_test_context_t));
    validate_alloc(ctx);
    tester->context = ctx;

    ctx->icolor = 0;
    ctx->iteration = 0;
    
    ctx->revert_surface = tester->state->canvas.surface;

    color_mode_t color_mode = display_get_color_mode(tester->state->mgd_display->display);
    bitdepth_t bd = color_mode_bitdepth(color_mode);
    int max_colors = 1 << bd;
    ctx->color_count = bd < 5 ? max_colors : MAX_COLORS;
    for (int i = 0; i < ctx->color_count; i++) {
        if (bd == BITDEPTH_1) {
            ctx->colors[i] = (i % 2) ? GRAYSCALE(255) : GRAYSCALE(0);
        } else {
            ctx->colors[i] = color_random();
        }
    }    
    
    canvas_fill(&tester->state->canvas, tester->state->fill_color);
    
    return CODE_SUCCESS;
}
