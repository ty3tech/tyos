#include "t3/gui/canvas.h"


void canvas_init(canvas_t *canvas, bounds_t bounds, bitdepth_t bitdepth) {
    canvas->bounds = bounds;
    canvas->bitdepth = bitdepth;
}

void canvas_set_pixel(canvas_t *canvas, px_t position, color_t color) {
}