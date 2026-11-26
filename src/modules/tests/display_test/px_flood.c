#include "t3/modules/tests/display_test/module.h"


#define PX_INCREMENT_CNT 100

typedef struct {
    int ipx;
    drawing_surface_t *revert_surface;
} px_flood_test_context_t;

static void __update(display_tester_t *tester) {
    if (tester->state->mgd_display->frame_buf != NULL && frame_buf_is_locked(tester->state->mgd_display->frame_buf)) {
        return;
    }
    
    px_flood_test_context_t *ctx = (px_flood_test_context_t *)tester->context;

    pt2_t px = {
        .x = ctx->ipx % rect2_width(&tester->state->canvas.surface->rect),
        .y = ctx->ipx / rect2_width(&tester->state->canvas.surface->rect),
    };

    uint16_t pxc = 1 + (ctx->ipx / PX_INCREMENT_CNT);

    // one line per row. a line per pixel takes longer to print than the pixel takes to draw
    if (px.x == 0) {
        info("px_flood: row %d of %d, color 0x%08x", px.y, rect2_height(&tester->state->canvas.surface->rect), tester->state->stroke_color);
    }
    
    if (pxc == 1) {
        canvas_draw_px(&tester->state->canvas, px.x, px.y, tester->state->stroke_color);
        ctx->ipx++;
    } else {
        while (pxc > 0 && px.y < rect2_height(&tester->state->canvas.surface->rect)) {
            int remain = minu16(pxc, rect2_width(&tester->state->canvas.surface->rect) - px.x);
            canvas_draw_hline(&tester->state->canvas, px.x, px.y, remain, tester->state->stroke_color, 1);
            pxc -= remain;
            ctx->ipx += remain;
            if (pxc > 0) {
                px.x = 0;
                px.y++;
            } else {
                px.x += remain;
            }
        }
    }

    if (tester->state->mgd_display->frame_buf != NULL) {
        try(frame_buf_write_to_display(tester->state->mgd_display->frame_buf, tester->state->mgd_display->display));
    }
    
    if (px.y >= rect2_height(&tester->state->canvas.surface->rect)) {
        info("px_flood: completed");
        event_emit(&tester->on_completed, tester, NULL);
        return;
    }
}

static void __dispose(display_tester_t *tester) {
    px_flood_test_context_t *ctx = (px_flood_test_context_t *)tester->context;
    // restore the original surface in case it was changed
    if (ctx->revert_surface != NULL) {
        canvas_set_surface(&tester->state->canvas, ctx->revert_surface);
    }

    if (tester->context) {
        FREE(tester->context);
    }
}

code_t px_flood_test_init(display_tester_t *tester) {
    tester->update = __update;
    tester->dispose = __dispose;

    px_flood_test_context_t *ctx = MALLOC0(sizeof(px_flood_test_context_t));
    validate_alloc(ctx);
    tester->context = ctx;

    ctx->ipx = 0;
    ctx->revert_surface = tester->state->canvas.surface;

    // px_flood writes one px at a time, so don't use a frame buffer if it is configured
    // canvas_set_surface(&tester->state->canvas, &tester->state->mgd_display->display->surface);
    
    canvas_fill(&tester->state->canvas, tester->state->fill_color);
    
    return CODE_SUCCESS;
}
