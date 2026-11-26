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

static void __update(display_tester_t *tester) {
    if (tester->state->mgd_display->frame_buf != NULL && frame_buf_is_locked(tester->state->mgd_display->frame_buf)) {
        return;
    }
    
    flash_fill_test_context_t *ctx = (flash_fill_test_context_t *)tester->context;

    if (ctx->iteration % 10000 == 0) {
        info("flash: filling canvas with color index %d: 0x%08x", ctx->icolor, ctx->colors[ctx->icolor]);
    }
    
    canvas_fill(&tester->state->canvas, ctx->colors[ctx->icolor]);

    if (tester->state->mgd_display->frame_buf != NULL) {
        try(frame_buf_write_to_display(tester->state->mgd_display->frame_buf, tester->state->mgd_display->display));
    }
    
    ctx->icolor++;
    if (ctx->icolor >= ctx->color_count) {
        ctx->icolor = 0;
        ctx->iteration++;
        if (ctx->iteration >= MAX_ITERATIONS) {
            info("flash test: completed");
            event_emit(&tester->on_completed, tester, NULL);
            return;
        } else {
            info("flash test: starting iteration %d", ctx->iteration);
        }
    }
}

static void __dispose(display_tester_t *tester) {
    flash_fill_test_context_t *ctx = (flash_fill_test_context_t *)tester->context;
    // restore the original surface in case it was changed
    if (ctx->revert_surface != NULL) {
        canvas_set_surface(&tester->state->canvas, ctx->revert_surface);
    }

    if (tester->context) {
        FREE(tester->context);
    }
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
        ctx->colors[i] = color_random();
        continue;

        switch (bd) {
            case BITDEPTH_1:
                ctx->colors[i] = (i % 2) ? GRAYSCALE(255) : GRAYSCALE(0);
                break;
            case BITDEPTH_3:
                {
                    uint8_t v = (i * 255) / 7;
                    ctx->colors[i] = RGB(v, v, v);
                }
                break;
            case BITDEPTH_8:
                {
                    uint8_t v = (i * 255) / 255;
                    ctx->colors[i] = RGB(v, v, v);
                }
                break;
            case BITDEPTH_12:
                {
                    uint8_t r = ((i >> 8) & 0x0F) * 17;
                    uint8_t g = ((i >> 4) & 0x0F) * 17;
                    uint8_t b = (i & 0x0F) * 17;
                    ctx->colors[i] = RGB(r, g, b);
                }
                break;
            case BITDEPTH_16:
                {
                    uint8_t r = ((i >> 11) & 0x1F) * 255 / 31;
                    uint8_t g = ((i >> 5) & 0x3F) * 255 / 63;
                    uint8_t b = (i & 0x1F) * 255 / 31;
                    ctx->colors[i] = RGB(r, g, b);
                }
                break;
            case BITDEPTH_18:
                {
                    uint8_t r = ((i >> 12) & 0x3F) * 255 / 63;
                    uint8_t g = ((i >> 6) & 0x3F) * 255 / 63;
                    uint8_t b = (i & 0x3F) * 255 / 63;
                    ctx->colors[i] = RGB(r, g, b);
                }
                break;
            case BITDEPTH_24:
            case BITDEPTH_32:
                {
                    uint8_t r = (i & 0xFF0000) >> 16;
                    uint8_t g = (i & 0x00FF00) >> 8;
                    uint8_t b = (i & 0x0000FF);
                    ctx->colors[i] = RGB(r, g, b);
                }
                break;
            default:
                ctx->colors[i] = RGB(255, 0, 255); // magenta for unsupported
                break;
        }
    }    

    
    canvas_fill(&tester->state->canvas, tester->state->fill_color);
    
    return CODE_SUCCESS;
}
