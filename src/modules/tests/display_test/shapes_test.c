// #include "t3/modules/tests/display_test/module.h"
// #include "t3/rand.h"
// #include "t3/gui/fonts/ascii.h"


// #define SHAPES_PROF_GRP "SHAPES_TEST"

// color_t __fill_color;
// static uint16_t __ishapes;
// static char __label_text_buf[32];

// typedef struct {
//     color_t fill_color;
//     uint16_t ishapes;
//     char label_text_buf[32];
// } shapes_test_context_t;

// void shape_test_update(display_tester_t *tester) {
//     canvas_t *canvas = &tester->state->canvas;
//     canvas_fill(canvas, tester->state->fill_color);

//     // pt1_t x = rand_len(0, 100);
//     // pt1_t y = rand_len(0, 100);
//     dim_t w = rand_len(2, 30);
//     dim_t h = rand_len(2, 30);
//     // color_t c = color16(randu16());

//     dim_t sw = rect2_width(&canvas->surface->rect);
//     pt1_t mx = sw / 2;
//     dim_t sh = rect2_height(&canvas->surface->rect);
//     pt1_t my = sh / 2;
    
//     PROF_BEGIN(fill_rect1, SHAPES_PROF_GRP);
//     // rect red - top left moving right
//     w = 20;
//     h = 12;
//     canvas_fill_rect(canvas, 
//         0 + __ishapes, 
//         0, 
//         w, h, RGB(255, 0, 0));
//     PROF_END();

//     // rect blue - top right moving down/left
//     PROF_BEGIN(fill_rect2, SHAPES_PROF_GRP);
//     w = 10;
//     h = 30;
//     canvas_fill_rect(canvas, 
//         sw - w - __ishapes, 
//         0 + __ishapes, 
//         w, h, RGB(0, 255, 0));
//         PROF_END();

//     // circle - bottom left moving right
//     PROF_BEGIN(fill_circle, SHAPES_PROF_GRP);
//     dim_t r = 10;
//     canvas_fill_circle(canvas, 
//         0 + (r / 2) + __ishapes, 
//         sh - (r / 2), 
//         r, RGB(0, 255, 0));
//         PROF_END();
    
//     // triangle - center moving left
//     w = 20;
//     h = 40;
//     PROF_BEGIN(fill_triangle, SHAPES_PROF_GRP);
//     canvas_fill_triangle(canvas, 
//         mx - __ishapes, my - (h / 2), 
//         mx - (w / 2) - __ishapes, my + (h / 2), 
//         mx + (w / 2) - __ishapes, my + (h / 2), 
//         RGB(255, 0, 255));
//         PROF_END();

//     PROF_BEGIN(draw_triangle, SHAPES_PROF_GRP);
//     canvas_draw_triangle(canvas, 
//         mx, my - (h / 2), 
//         mx - (w / 2), my + (h / 2), 
//         mx + (w / 2), my + (h / 2), 
//         RGB(255, 0, 255), 3);
//         PROF_END();

//     PROF_BEGIN(fill_round_rect, SHAPES_PROF_GRP);
//     // round_rect - bottom right moving up/left
//     canvas_fill_round_rect(canvas, sw - 40 - __ishapes,   
//         sh - 40 - __ishapes, 
//         40, 40, 8, RGB(0, 255, 255));
//     PROF_END();

//     // canvas_draw_rect(&canvas, sw - 40 - __ishapes,   
//     //     sh - 40 - __ishapes, 
//     //     40, 40, RGB(255, 0, 0));

//     if (__ishapes > rect2_height(&canvas->surface->rect)) {
//         __ishapes = 0;
//     }

//     __ishapes++;

//     PROF_BEGIN(draw_text, SHAPES_PROF_GRP);
//     snprintf(__label_text_buf, sizeof(__label_text_buf), "FPS: %.2f  DPS: %.2f", fps, dps);
//     canvas_draw_text(canvas, 0, 0, __label_text_buf, GRAYSCALE(255), NULL, &ascii_font, 1, NULL);
//     PROF_END();
// }

// static void __test_rotation() {
//     if (!display_test_mod.display.can_rotate(&display_test_mod.display)) {
//         error(CODE_UNSUPPORTED, "display driver %s does not support rotation", debug_name_get(display_test_mod.display.driver));
//         return;
//     }

//     canvas_fill(&canvas, fill_color);

//     color_t colors[4] = {
//         RGB(255, 0, 0), // red
//         RGB(0, 255, 0), // green
//         RGB(0, 0, 255), // blue
//         RGB(255, 0, 255) // purple?
//     };
//     int r = 0;
//     color_t color;

//     for (int r = 0; r < 4; r++) {
//         debug("rotation %d", r);
//         color = colors[r];
//         display_test_mod.display.set_rotation(&display_test_mod.display, r);
//         // st7735_set_rotation(&st7735, r);
        
//         for (int y = 0; y < rect2_height(&display_test_mod.display.surface.rect); y++) {
//             for (int x = 0; x < rect2_width(&display_test_mod.display.surface.rect); x++) {
//                 canvas_draw_px(&canvas, x, y, color);
//                 sleep_us(100);
//             }
//         }
//     }
// }

// void shape_test_dispose(display_tester_t *tester) {
//     if (tester->context) {
//         FREE(tester->context);
//     }
// }

// code_t shapes_test_init(display_tester_t *tester) {
// #if OS_CAPS(CORE_PERF)
//     perf_group_set_auto_print(SHAPES_PROF_GRP, time_convert(5, TIME_PREC_S, TIME_PREC_TICKS));
// #endif

//     tester->update = shape_test_update;
//     tester->dispose = shape_test_dispose;
//     tester->context = MALLOC0(sizeof(shapes_test_context_t));
//     validate_alloc(tester->context);
//     event_init(&tester->on_completed);
//     return CODE_SUCCESS;
// }