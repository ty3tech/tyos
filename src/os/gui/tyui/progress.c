#include "t3/gui/tyui/progress.h"



static code_t __tyui_progress_draw_vertical(canvas_t *canvas, tyui_progress_params_t *params, tyui_progress_theme_t *theme) {
    bounds2_t bounds = {.pos = params->pos, .size = {.width = theme->size, .height = params->length}};

    if (theme->bg_color != COLOR_NONE) {
        canvas_fill_bounds(canvas, &bounds, theme->bg_color);
    }

    float value = clampf(params->value, params->min, params->max);
    float value_progress = (value - params->min) / (params->max - params->min);
    float fg_len = params->length * value_progress;
    
    if (params->is_inverted) {
        value_progress = 1.0f - value_progress;
    }
    if (value_progress < 0.0f || value_progress > 1.0f) {
        return error(CODE_INVALID_VALUE, "__tyui_progress_draw_vertical: progress value out of bounds");
    }
    float filled_length = params->length * value_progress;
    bounds2_t filled_bounds = {
        .pos = {bounds.pos.x, bounds.pos.y + (params->length - filled_length)},
        .size = {bounds.size.width, filled_length}
    };

    if (theme->segments != NULL) {
        if (theme->segments_count == 0) {
            slen_t i = 0;
            tyui_progress_segment_theme_t *segment = &theme->segments[0];
            while (segment != NULL) {
                i++;
                segment =  &theme->segments[i];
            }
            theme->segments_count = i;
        }
        if (theme->segments_count == 0) {
            return error(CODE_INVALID_SIZE, "__tyui_progress_draw_vertical: segments_count is 0");
        }

        bounds2_t segment_bg_bounds = {
            .pos = {bounds.pos.x, 0},
            .size = {bounds.size.width, 0}
        };
        bounds2_t segment_fg_bounds = segment_bg_bounds;

        for (slen_t iseg = 0; iseg < theme->segments_count; iseg++) {
            tyui_progress_segment_theme_t *segment = &theme->segments[iseg];
            if (segment == NULL) {
                continue;
            } else if (segment->start < 0.0f || segment->end > 1.0f) {
                return error(CODE_INVALID_VALUE, "__tyui_progress_draw_vertical: segment start or end out of bounds");
            }
            
            float segment_length = (float)params->length * (segment->end - segment->start);
            if (segment_length <= 0.0f) {
                return error(CODE_INVALID_VALUE, "__tyui_progress_draw_vertical: segment_length[%d] is <= 0", iseg);
            }

            // non-inverse segments flow from bottom to top, but the bounds are always from top to bottom
            if (params->is_inverted) {

            } else {
                if (segment->start < value_progress) {
                    // segment start is below or at the value progress, so we can fill it at least partially
                    segment_fg_bounds.pos.y = bounds.pos.y + ((float)params->length * (1.0f - segment->end));

                    if (segment->end > value_progress) {
                        // segment end is above the value progress, so we fill only up to the value progress
                        segment_fg_bounds.size.height = params->length * (value_progress - segment->start);
                    } else if (segment->end <= value_progress) {
                        // if segment end is above or at the value progress, fill the whole segment
                        segment_fg_bounds.size.height = segment_length;
                    } else {
                        // really shouldn't reach here, means that end is <= start, but just in case
                        segment_fg_bounds.size.height = 0;
                    }
                } else {
                    // value progress has not reached this segment yet, no foreground fill
                    segment_fg_bounds.pos.y = bounds.pos.y + ((float)params->length * segment->start);
                    segment_fg_bounds.size.height = 0; // no foreground fill for this segment
                }
                
                // background should fill whatever amount of the segment is not filled by the foreground
                segment_bg_bounds.pos.y = segment_fg_bounds.pos.y + (segment_length - segment_fg_bounds.size.height);
                segment_bg_bounds.size.height = segment_length - segment_fg_bounds.size.height;
                if (segment_bg_bounds.size.height < 0) {
                    segment_bg_bounds.size.height = 0; // ensure we don't draw negative height
                }
            }

            if (segment->bg_colors != NULL && segment->fg_colors != NULL) {
                if (segment->colors_count == 0) {
                    len_t bg_colors_count = len(segment->bg_colors, sizeof(color_t));
                    len_t fg_colors_count = len(segment->fg_colors, sizeof(color_t));

                    if (bg_colors_count != fg_colors_count) {
                        return error(CODE_INVALID_SIZE, "__tyui_progress_draw_vertical: segment bg_colors_count != fg_colors_count");
                    }
                    
                    segment->colors_count = bg_colors_count;

                    if (segment->colors_count == 0) {
                        return error(CODE_INVALID_SIZE, "__tyui_progress_draw_vertical: segment colors_count is 0");
                    }
                }

                return error(CODE_UNIMPLEMENTED, "__tyui_progress_draw_vertical: segment colors not implemented yet");
            } else if (segment->gradient != NULL) {
                return error(CODE_UNIMPLEMENTED, "__tyui_progress_draw_vertical: segment gradient not implemented yet");
            } else if (segment->bg_color != COLOR_NONE && segment->fg_color != COLOR_NONE) {
                // solid color segment
                if (segment_fg_bounds.size.height > 0) {
                    canvas_fill_bounds(canvas, &segment_fg_bounds, segment->fg_color);
                }
                if (segment_bg_bounds.size.height > 0) {
                    canvas_fill_bounds(canvas, &segment_bg_bounds, segment->bg_color);
                }
            } else {
                // no colors or gradient, skip this segment
                error(CODE_INVALID_STATE, "__tyui_progress_draw_vertical: segment has no colors or gradient");
                continue;
            }

            // TODO: take into account inverse...
            // in normal mode, when vertical, the segments should be drawn from bottom to top
            // in inverted mode, the segments should be drawn from top to bottom
            // bounds2_t segment_bounds = {
            //     .pos = {bounds.pos.x, bounds.pos.y + bounds.size.height - segment_start},
            //     .size = {bounds.size.width, segment_length}
            // };
            // bounds2_t step_bounds = {
            //     .pos = segment_bounds.pos,
            //     .size = {bounds.size.width, 0}
            // };

            // if (segment->bg_colors != NULL && segment->fg_colors != NULL) {
            //     divmodf_result_t divmod = divmodf((float)segment->steps, (float)segment->colors_count);

            //     if (GUI_BORDER_THEME_IS_NONE(segment->border)) {
            //         // segment steps of the same color stack up until the next color
            //         for (slen_t icolor = 0; icolor < segment->colors_count; icolor++) {
            //             if (segment->steps > 0) {
            //                 slen_t steps_per_color = divmod.quotient;
            //                 if (divmod.remainder > 0 && icolor == 0) {
            //                     steps_per_color++; // first color gets the remainder
            //                 }

            //                 udim_t step_size = segment_bounds.size.height / steps_per_color;

            //                 for (slen_t istep = 0; istep < steps_per_color; istep++) {
            //                     if (step_bounds.pos.y + (step_bounds.size.height * istep) > segment_end) {
            //                         // if the step goes beyond the segment end, break
            //                         break;
            //                     }

            //                     step_bounds.size.height += step_size;
            //                 }

            //                 canvas_fill_bounds(canvas, &step_bounds, segment->fg_colors[icolor]);

            //                 step_bounds.pos.y += step_bounds.size.height; // move to the next step position
            //                 step_bounds.size.height = 0; // reset the step size for the next color
            //                 if (step_bounds.pos.y >= segment_end) {
            //                     // if we reached the end of the segment, break
            //                     break;
            //                 }
            //             } else {
            //                 segment->
            //             }
            //         }
            //     } else {
            //         // each segment step is a color block with a border
            //         bounds2_t step_bounds = {
            //             .pos = {segment_bounds.pos.x, segment_bounds.pos.y},
            //             .size = {segment_bounds.size.width, segment_length}
            //         };

            //         for (slen_t icolor = 0; icolor < segment->colors_count; icolor++) {
            //             slen_t steps_per_color = divmod.quotient;
            //             if (divmod.remainder > 0 && icolor == 0) {
            //                 steps_per_color++; // first color gets the remainder
            //             }

            //             if (steps_per_color <= 0) {
            //                 error(CODE_INVALID_STATE,  "__tyui_progress_draw_vertical: steps_per_color is 0 or less");
            //                 steps_per_color = 1; // at least one step per color
            //             }

            //             for (slen_t istep = 0; istep < steps_per_color; istep++) {
            //                 step_bounds.pos.x = segment_bounds.pos.x;
            //                 step_bounds.size.width = segment_bounds.size.width;
            //                 step_bounds.pos.y = segment_bounds.pos.y + (segment_length * istep);
            //                 step_bounds.size.height = segment_length;

            //                 // TODO: finish rendering steps with border (stacked blocks)
            //                 return error(CODE_UNIMPLEMENTED, "__tyui_progress_draw_vertical: steps with border not implemented yet");

            //                 // if (icolor < segment->colors_count) {
            //                 //     canvas_fill_bounds(canvas, &step_bounds, segment->colors[icolor]);
            //                 // } else {
            //                 //     // if we run out of colors, use the last color
            //                 //     canvas_fill_bounds(canvas, &step_bounds, segment->colors[segment->colors_count - 1]);
            //                 // }
            //             }
            //         }
            //     }
            // } else if (segment->gradient != NULL) {
            //     // TODO: color gradients
            //     // need an abstraction like "brush" that can handle gradients and solid colors, patterns, etc.
            //     // so we don't have to have separate functions for each type of draw call with gradients instead of colors
            //     // canvas_fill_color_gradient(canvas, &segment_bounds, segment->colors, segment->steps, segment_start, segment_end);
            //     return error(CODE_UNIMPLEMENTED, "__tyui_progress_draw_vertical: color gradients not implemented yet");
            // } else {
            //     canvas_fill_bounds(canvas, &segment_bounds, segment->color);
            // }

            segment_bg_bounds.pos.y += segment_length;
            segment_fg_bounds.pos.y += segment_length;
            segment_bg_bounds.size.height = 0; // reset the segment size for the next segment
            segment_fg_bounds.size.height = 0; // reset the segment size for the next segment
        }
    }

    if (!GUI_BORDER_THEME_IS_NONE(theme->border)) {
        canvas_draw_bounds(canvas, &bounds, theme->border.color, theme->border.thickness);
    }

    return CODE_SUCCESS;
}

static code_t __tyui_progress_draw_horizontal(canvas_t *canvas, tyui_progress_params_t *params, tyui_progress_theme_t *theme) {
    bounds2_t bounds = {.pos = params->pos, .size = {.width = params->length, .height = theme->size}};
}

code_t tyui_progress_draw(canvas_t *canvas, tyui_progress_params_t *params) {
    if (params == NULL) {
        params = &TYUI_PROGRESS_PARAMS();
    }

    tyui_progress_theme_t *theme = params->theme ? params->theme : &TYUI_PROGRESS_THEME_DEFAULT();

    if (params->is_vertical) {
        return __tyui_progress_draw_vertical(canvas, params, theme);
    } else {
        return __tyui_progress_draw_horizontal(canvas, params, theme);
    }
}
