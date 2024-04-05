#ifdef T3_MOD_CORE_PLOT

#include "t3/math.h"
#include "t3/log.h"

bool __plot_validate_pt(plot_t *self, float x, float y) {
    if (self->xconstraint) {
        if (x < self->xconstraint->x || x > self->xconstraint->y) {
            raise_error_msgf("x=%f, must be between %f and %f", x, self->xconstraint->x, self->xconstraint->y);
            return false;
        }
        if (y < self->yconstraint->y || y > self->yconstraint->y) {
            raise_error_msgf("y=%f, must be between %f and %f", y, self->yconstraint->x, self->yconstraint->y);
            return false;
        }
    }

    return true;
}


void plot_calc_range(plot_t *self) {
    float *xmin = NULL;
    float *xmax = NULL;
    float *ymin = NULL;
    float *ymax = NULL;

    for (uint8_t i = 0; i < self->size; i++) {
        if (xmin == NULL || self->pts[i].x < *xmin) {
            xmin = &self->pts[i].x;
        }
        if (ymin == NULL || self->pts[i].y < *ymin) {
            ymin = &self->pts[i].y;
        }
        if (xmax == NULL || self->pts[i].x > *xmax) {
            xmax = &self->pts[i].x;
        }
        if (ymax == NULL || self->pts[i].y > *ymax) {
            ymax = &self->pts[i].y;
        }
    }

    self->xrange.x = xmin != NULL ? *xmin : 0;
    self->xrange.y = xmax != NULL ? *xmax : 0;
    self->yrange.x = ymin != NULL ? *ymin : 0;
    self->yrange.y = ymax != NULL ? *ymax : 0;
    // debug("plot xrange[%.3f, %.3f], yrange[%.3f, %.3f]", self->xrange.x, self->xrange.y, self->yrange.x, self->yrange.y);
}

plot_t *plot_create(uint8_t size, plot_pt_t *pts, vector2_t *xconstraint, vector2_t *yconstraint) {
    plot_t *self = talloc(sizeof(plot_t));
    return plot_init(self, size, pts, xconstraint, yconstraint);
}

plot_t *plot_init(plot_t *self, uint8_t size, plot_pt_t pts[], vector2_t *xconstraint, vector2_t *yconstraint) {
    // self->pts = talloc(sizeof(plot_pt_t) * size);
    // if (pts != NULL) {
    //     for (uint8_t i = 0; i < size; i++) {
    //         self->pts[i].x = pts[i].x;
    //         self->pts[i].y = pts[i].y;
    //         self->pts[i].f = pts[i].f;
    //     }
    // } else {
    //     for (uint8_t i = 0; i < size; i++) {
    //         self->pts[i].x = 0;
    //         self->pts[i].y = 0;
    //         self->pts[i].f = 0;
    //     }
    // }
    // self->pts = memcpy(self->pts, &pts, sizeof(plot_pt_t) * size);
    // debug("copied %i pts to plot", size);
    self->size = 0;
    self->pts = NULL;
    self->xconstraint = xconstraint;
    self->yconstraint = yconstraint;
    plot_add_pts(self, size, pts);
    // plot_calc_range(self);
    return self;
}

void plot_create_pt(plot_t *self, float x, float y, float f) {
    if (__plot_validate_pt(self, x, y)) {
        self->size++;
        self->pts = trealloc(self->pts, sizeof(plot_pt_t) * self->size);
        plot_pt_t *pt = &self->pts[self->size - 1];
        pt->x = x;
        pt->y = y;
        pt->f = f;
        plot_calc_range(self);
    }
}

void plot_add_pt(plot_t *self, plot_pt_t pt) {
    if (__plot_validate_pt(self, pt.x, pt.y)) {
        self->size++;
        self->pts = trealloc(self->pts, sizeof(plot_pt_t) * self->size);
        self->pts[self->size - 1] = pt;
        plot_calc_range(self);
    }
}

void plot_add_pts(plot_t *self, uint8_t len, plot_pt_t pts[]) {
    self->size += len;

    if (self->size > 0) {
        if (self->pts == NULL) {
            self->pts = talloc(sizeof(plot_pt_t) * self->size);
        } else {
            self->pts = trealloc(self->pts, sizeof(plot_pt_t) * self->size);
        }
        uint8_t invalid = 0;
        for (uint8_t i = 0; i < len; i++) {
            if (__plot_validate_pt(self, pts[i].x, pts[i].y)) {
                self->pts[(self->size - len) + i] = pts[i];
                // debug("added pt [%.3f, %.3f] at index %i", pts[i].x, pts[i].y, (self->size - len) + i);
            } else {
                invalid++;
            }
        }

        if (invalid > 0) {
            self->size -= invalid;
            self->pts = trealloc(self->pts, sizeof(plot_pt_t) * self->size);
        }

        plot_calc_range(self);
    }
}

void plot_clear(plot_t *self) {
    tfree(self->pts, sizeof(plot_pt_t) * self->size);
    self->pts = NULL;
    self->size = 0;
    plot_calc_range(self);
}

float plot_get_value(plot_t *self, float x) {
    if (self->size == 0) {
        raise_error_msg("plot has 0 pts");
        return 0;
    } else if (self->size == 1) {
        return self->pts[0].y;
    }

    plot_pt_t *prev_pt = NULL;

    for (uint8_t i = 0; i < self->size; i++) {
        plot_pt_t *pt = &self->pts[i];
        if (x <= pt->x) {
            if (i == 0) {
                return pt->y;
            } else {
                prev_pt = &self->pts[i - 1];
                // x progress beyond prev_pt
                float xp = x - prev_pt->x;
                // dist diff between prev_pt and pt
                float xd = pt->x - prev_pt->x;
                // amp diff between prev_pt and pt
                float yd = pt->y - prev_pt->y;
                
                // x blend factor
                float xb = xp / xd;
                // y blend factor
                float yb = yd * xb;
                
                return prev_pt->y + yb;
            }
        }
    }

    // if we get here, we've run out of points and should assume the last point is the amplitude
    return self->pts[self->size - 1].y;
}

void plot_dispose(plot_t **plot) {
    if (plot) {
        plot_t *self = *plot;
        if (self) {
            plot_clear(self);
            tfree(self, sizeof(plot_t));
        }
        plot = NULL;
    }
}

#endif