#pragma once

#include "t3/math2df.h"


#if SYS_CAPS(CORE_PLOT)

typedef struct {
    float x;
    float y;
    float f;
} plot_pt_t;

typedef struct {
    plot_pt_t *pts;
    vector2_t xrange;
    vector2_t yrange;
    vector2_t *xconstraint;
    vector2_t *yconstraint;
    uint8_t size;
} plot_t;


//**** PLOT ****//
plot_t *plot_create(uint8_t size, plot_pt_t *pts, vector2_t *xconstraint, vector2_t *yconstraint);
plot_t *plot_init(plot_t *self, uint8_t size, plot_pt_t *pts, vector2_t *xconstraint, vector2_t *yconstraint);
void plot_create_pt(plot_t *self, float x, float y, float f);
void plot_add_pt(plot_t *self, plot_pt_t pt);
void plot_add_pts(plot_t *self, uint8_t len, plot_pt_t pts[]);
void plot_calc_range(plot_t *self);
void plot_clear(plot_t *self);
float plot_get_value(plot_t *self, float x);
void plot_dispose(plot_t **plot);

#endif
