#include "t3/shapes.h"
#include "t3/mem.h"


#if OS_CAPS(CORE_SHAPES)

static code_t __validate_shape(shape_t *shape) {
    validate(shape != NULL);

#if OS_CAPS(CORE_MATH2D)
    // only int16 precision is currently implemented
    if (shape->precision == SHAPE_PRECISION_INT16) {
        return CODE_SUCCESS;
    }
#endif

    return error(CODE_INVALID_ARGS, "__validate_shape: shape_precision: %d is supported in the current configuration.", shape->precision);
}

static code_t __validate_shapef(shape_t *shape) {
    validate(shape != NULL);

#if OS_CAPS(CORE_MATH2DF)
    // only float32 precision is currently implemented
    if (shape->precision == SHAPE_PRECISION_FLOAT32) {
        return CODE_SUCCESS;
    }
#endif

    return error(CODE_INVALID_ARGS, "__validate_shape: shape_precision: %d is supported in the current configuration.", shape->precision);
}

static code_t __validate_any_shape(shape_t *shape) {
    if (__validate_shape(shape) == CODE_SUCCESS || __validate_shapef(shape) == CODE_SUCCESS) {
        return CODE_SUCCESS;
    } else {
        return error(CODE_INVALID_ARGS, "__validate_any_shape: shape_precision: %d is not supported in the current configuration.", shape->precision);
    }
}

shape_t shape_create(shape_type_t type, shape_precision_t precision, void *shape_data) {
    shape_t shape = {0};
    shape_init(&shape, type, precision, shape_data);
    return shape;
}

code_t shape_init(shape_t *shape, shape_type_t type, shape_precision_t precision, void *shape_data) {
    validate_not_null(shape);
    shape->type = type;
    shape->precision = precision;
    shape->data = shape_data;
    __validate_any_shape(shape);
    return CODE_SUCCESS;
}

shape_t shape_clone(shape_t *shape) {
    if_not_try(__validate_any_shape(shape)) {
        return (shape_t){0};
    }
    
    shape_t copy = { 
        .type = shape->type,
        .precision = shape->precision
    };
    
    if (shape->precision == SHAPE_PRECISION_INT16) {
        switch (shape->type){
            case SHAPE_CIRCLE:
                copy.data = MALLOC(sizeof(circle2_t));
                *(circle2_t *)copy.data = *(circle2_t *)shape->data;
                break;
            case SHAPE_ELLIPSE:
                copy.data = MALLOC(sizeof(ellipse2_t));
                *(ellipse2_t *)copy.data = *(ellipse2_t *)shape->data;
                break;
            case SHAPE_BOUNDS:
                copy.data = MALLOC(sizeof(bounds2_t));
                *(bounds2_t *)copy.data = *(bounds2_t *)shape->data;
                break;
            case SHAPE_LINE:
                copy.data = MALLOC(sizeof(line2_t));
                *(line2_t *)copy.data = *(line2_t *)shape->data;
                break;
            case SHAPE_POLYGON:
                copy.data = MALLOC(sizeof(polygon2_t));
                *(polygon2_t *)copy.data = *(polygon2_t *)shape->data;
                break;
            case SHAPE_RECT:
                copy.data = MALLOC(sizeof(rect2_t));
                *(rect2_t *)copy.data = *(rect2_t *)shape->data;
                break;
            case SHAPE_ROUND_RECT:
                copy.data = MALLOC(sizeof(round_rect2_t));
                *(round_rect2_t *)copy.data = *(round_rect2_t *)shape->data;
                break;
            case SHAPE_SQUARE:
                copy.data = MALLOC(sizeof(square2_t));
                *(square2_t *)copy.data = *(square2_t *)shape->data;
                break;
            case SHAPE_TRIANGLE:
                copy.data = MALLOC(sizeof(triangle2_t));
                *(triangle2_t *)copy.data = *(triangle2_t *)shape->data;
                break;
            default:
                error(CODE_UNIMPLEMENTED, "shape_clone: unimplemented shape_type: %u", shape->type);
        }
    } else if (shape->precision == SHAPE_PRECISION_FLOAT32) {
        switch (shape->type){
            case SHAPE_CIRCLE:
                copy.data = MALLOC(sizeof(circle2f_t));
                *(circle2f_t *)copy.data = *(circle2f_t *)shape->data;
                break;
            case SHAPE_ELLIPSE:
                copy.data = MALLOC(sizeof(ellipse2f_t));
                *(ellipse2f_t *)copy.data = *(ellipse2f_t *)shape->data;
                break;
            case SHAPE_BOUNDS:
                copy.data = MALLOC(sizeof(bounds2f_t));
                *(bounds2f_t *)copy.data = *(bounds2f_t *)shape->data;
                break;
            case SHAPE_LINE:
                copy.data = MALLOC(sizeof(line2f_t));
                *(line2f_t *)copy.data = *(line2f_t *)shape->data;
                break;
            case SHAPE_POLYGON:
                copy.data = MALLOC(sizeof(polygon2f_t));
                *(polygon2f_t *)copy.data = *(polygon2f_t *)shape->data;
                break;
            case SHAPE_RECT:
                copy.data = MALLOC(sizeof(rect2f_t));
                *(rect2f_t *)copy.data = *(rect2f_t *)shape->data;
                break;
            case SHAPE_ROUND_RECT:
                copy.data = MALLOC(sizeof(round_rect2f_t));
                *(round_rect2f_t *)copy.data = *(round_rect2f_t *)shape->data;
                break;
            case SHAPE_SQUARE:
                copy.data = MALLOC(sizeof(square2f_t));
                *(square2f_t *)copy.data = *(square2f_t *)shape->data;
                break;
            case SHAPE_TRIANGLE:
                copy.data = MALLOC(sizeof(triangle2f_t));
                *(triangle2f_t *)copy.data = *(triangle2f_t *)shape->data;
                break;
            default:
                error(CODE_UNIMPLEMENTED, "shape_clone: unimplemented shape_type: %u", shape->type);
        }
    } else {
        error(CODE_UNIMPLEMENTED, "shape_clone: unimplemented shape_precision: %u", shape->precision);
    }
    
    return copy;
}

code_t shape_copy(shape_t *dst, shape_t *src) {
    validatec(dst != NULL, CODE_NULL_REF);
    validatec(src != NULL, CODE_NULL_REF);
    shape_t clone = shape_clone(src);
    dst->type = src->type;
    dst->precision = src->precision;
    dst->data = clone.data;
    return CODE_SUCCESS;
}


//======== INTEGER SHAPES ========//
#if OS_CAPS(CORE_MATH2D)


bounds2_t shape_get_bounds(shape_t *shape) {
    if (__validate_shape(shape) < CODE_SUCCESS) {
        return (bounds2_t){ 0 };
    }

    // TODO: verify all of these are correct
    if (shape->data == NULL) {
        return (bounds2_t){
            .pos = { 0, 0 },
            .size = { 0, 0 }
        };
    }
    
    switch (shape->type) {
        case SHAPE_RECT:
            return rect2_to_bounds2((rect2_t *)shape->data, ANCHOR_TOP_LEFT);
        case SHAPE_ROUND_RECT:
            return rect2_to_bounds2(&((round_rect2_t *)shape->data)->rect, ANCHOR_TOP_LEFT);
        case SHAPE_CIRCLE:
            circle2_t *circle = (circle2_t *)shape->data;
            return (bounds2_t){
                .pos = circle->center,
                .size = size2(circle->radius * 2, circle->radius * 2)
            };
        case SHAPE_ELLIPSE:
            ellipse2_t *ellipse = (ellipse2_t *)shape->data;
            return (bounds2_t){
                .pos = pt2_sub(ellipse->center, pt2(ellipse->radius.width, ellipse->radius.height)),
                .size = size2(ellipse->radius.width * 2, ellipse->radius.height * 2),
                .anchor = ANCHOR_TOP_LEFT
            };
        case SHAPE_TRIANGLE:
            triangle2_t *triangle = (triangle2_t *)shape->data;
            pt2_t ttl = {
                .x = min16(triangle->p0.x, min16(triangle->p1.x, triangle->p2.x)),
                .y = min16(triangle->p0.y, min16(triangle->p1.y, triangle->p2.y))
            };
            pt2_t tbr = {
                .x = max16(triangle->p0.x, max16(triangle->p1.x, triangle->p2.x)),
                .y = max16(triangle->p0.y, max16(triangle->p1.y, triangle->p2.y))
            };
            return (bounds2_t){
                .pos = pt2_div(pt2_add(ttl, tbr), 2),
                .size = pt2_to_size2(pt2_sub(tbr, ttl))
            };
        case SHAPE_LINE:
            line2_t *line = (line2_t *)shape->data;
            return (bounds2_t){
                .pos = pt2_div(pt2_add(line->start, line->end), 2),
                .size = pt2_to_size2(pt2_sub(line->end, line->start))
            };
        case SHAPE_POLYGON:
            polygon2_t *polygon = (polygon2_t *)shape->data;
            pt2_t ptl = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            pt2_t pbr = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            for (int i = 1; i < polygon->pt_count; i++) {
                ptl.x = min16(ptl.x, polygon->pts[i].x);
                ptl.y = min16(ptl.y, polygon->pts[i].y);
                pbr.x = max16(pbr.x, polygon->pts[i].x);
                pbr.y = max16(pbr.y, polygon->pts[i].y);
            }
            return (bounds2_t){
                .pos = pt2_div(pt2_add(ptl, pbr), 2),
                .size = pt2_to_size2(pt2_sub(pbr, ptl))
            };
        case SHAPE_SQUARE:
            square2_t *square = (square2_t *)shape->data;
            return (bounds2_t){
                .pos = square->center,
                .size = size2(square->size, square->size)
            };
        case SHAPE_BOUNDS:
            return *(bounds2_t *)shape->data;
        default:
            error(CODE_UNIMPLEMENTED, "shape_get_bounds: unimplemented shape_type: %u", shape->type);
            return (bounds2_t){ {0, 0}, {0, 0}, ANCHOR_TOP_LEFT };
    }
}

rect2_t shape_get_rect(shape_t *shape) {
    if (__validate_shape(shape) < CODE_SUCCESS) {
        return (rect2_t){ 0 };
    }

    bounds2_t bounds = shape_get_bounds(shape);
    return bounds2_to_rect2(&bounds);
}

code_t shape_offset(shape_t *shape, pt2_t offset) {
    try_fail(__validate_shape(shape));

    switch (shape->type) {
        case SHAPE_RECT:
            rect2_t *rect = (rect2_t *)shape->data;
            rect->tl = pt2_add(rect->tl, offset);
            rect->br = pt2_add(rect->br, offset);
            break;
        case SHAPE_ROUND_RECT:
            round_rect2_t *rrect = (round_rect2_t *)shape->data;
            rrect->rect.tl = pt2_add(rrect->rect.tl, offset);
            rrect->rect.br = pt2_add(rrect->rect.br, offset);
            break;
        case SHAPE_CIRCLE:
            circle2_t *circle = (circle2_t *)shape->data;
            circle->center = pt2_add(circle->center, offset);
            break;
        case SHAPE_ELLIPSE:
            ellipse2_t *ellipse = (ellipse2_t *)shape->data;
            ellipse->center = pt2_add(ellipse->center, offset);
            break;
        case SHAPE_TRIANGLE:
            triangle2_t *triangle = (triangle2_t *)shape->data;
            triangle->p0 = pt2_add(triangle->p0, offset);
            triangle->p1 = pt2_add(triangle->p1, offset);
            triangle->p2 = pt2_add(triangle->p2, offset);
            break;
        case SHAPE_LINE:
            line2_t *line = (line2_t *)shape->data;
            line->start = pt2_add(line->start, offset);
            line->end = pt2_add(line->end, offset);
            break;
        case SHAPE_POLYGON:
            polygon2_t *polygon = (polygon2_t *)shape->data;
            for (int i = 0; i < polygon->pt_count; i++) {
                polygon->pts[i] = pt2_add(polygon->pts[i], offset);
            }
            break;
        case SHAPE_SQUARE:
            square2_t *square = (square2_t *)shape->data;
            square->center = pt2_add(square->center, offset);
            break;
        case SHAPE_BOUNDS:
            bounds2_t *bounds = (bounds2_t *)shape->data;
            bounds->pos = pt2_add(bounds->pos, offset);
            break;
        default:
            return error(CODE_UNIMPLEMENTED, "shape_offset: unimplemented shape_type: %u", shape->type);
    }
    return CODE_SUCCESS;
}

code_t shape_resize(shape_t *shape, size2_t new_size) {
    try_fail(__validate_shape(shape));
    
    switch (shape->type) {
        case SHAPE_RECT:
            rect2_t *rect = (rect2_t *)shape->data;
            rect->br = (pt2_t){
                .x = rect->tl.x + new_size.width,
                .y = rect->tl.y + new_size.height
            };
            break;
        case SHAPE_ROUND_RECT:
            round_rect2_t *rrect = (round_rect2_t *)shape->data;
            rrect->rect.br = (pt2_t){
                .x = rrect->rect.tl.x + new_size.width,
                .y = rrect->rect.tl.y + new_size.height
            };
            break;
        case SHAPE_CIRCLE:
            circle2_t *circle = (circle2_t *)shape->data;
            circle->radius = max16(new_size.width, new_size.height) / 2;
            break;
        case SHAPE_ELLIPSE:
            ellipse2_t *ellipse = (ellipse2_t *)shape->data;
            ellipse->radius = size2_div(new_size, 2);
            break;
        case SHAPE_TRIANGLE:
            //TODO: resize triangle
            // triangle2_t *triangle = (triangle2_t *)shape->data;
            // pt2_t ttl = {
            //     .x = min16(triangle->p0.x, min16(triangle->p1.x, triangle->p2.x)),
            //     .y = min16(triangle->p0.y, min16(triangle->p1.y, triangle->p2.y))
            // };
            // pt2_t tbr = {
            //     .x = max16(triangle->p0.x, max16(triangle->p1.x, triangle->p2.x)),
            //     .y = max16(triangle->p0.y, max16(triangle->p1.y, triangle->p2.y))
            // };
            return error(CODE_UNIMPLEMENTED, "shape_resize: unimplemented shape_type: %u", shape->type);
            break;
        case SHAPE_LINE:
            line2_t *line = (line2_t *)shape->data;
            // rect2_t temp_rect = rect2(line->start.x, line->start.y, line->end.x, line->end.y);
            shape_t rect_shape = {
                .data = &rect,
                .type = SHAPE_RECT
            };

            shape_resize(&rect_shape, new_size);

            line->start = rect->tl;
            line->end = rect->br;
            break;
        case SHAPE_POLYGON:
            polygon2_t *polygon = (polygon2_t *)shape->data;
            pt2_t ptl = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            pt2_t pbr = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            for (int i = 1; i < polygon->pt_count; i++) {
                ptl.x = min16(ptl.x, polygon->pts[i].x);
                ptl.y = min16(ptl.y, polygon->pts[i].y);
                pbr.x = max16(pbr.x, polygon->pts[i].x);
                pbr.y = max16(pbr.y, polygon->pts[i].y);
            }
            //TODO: resize triangle
            break;
        case SHAPE_SQUARE:
            square2_t *square = (square2_t *)shape->data;
            square->size = size2_mag(new_size);
            break;
        case SHAPE_BOUNDS:
            bounds2_t *bounds = (bounds2_t *)shape->data;
            bounds->size = new_size;
            break;
        default:
            return error(CODE_UNIMPLEMENTED, "shape_get_bounds: unimplemented shape_type: %u", shape->type);
    }
    return CODE_SUCCESS;
}

pt2_t shape_get_center(shape_t *shape) {
    if_not_try(__validate_shape(shape)) {
        return (pt2_t){0, 0};
    }

    switch (shape->type) {
        case SHAPE_RECT: {
            rect2_t *rect = (rect2_t *)shape->data;
            return (pt2_t) {
                .x = rect->tl.x + (rect2_width(rect) / 2),
                .y = rect->tl.y + (rect2_height(rect) / 2),
            };
        }
        case SHAPE_ROUND_RECT: {
            round_rect2_t *round_rect = (round_rect2_t *)shape->data;
            return (pt2_t) {
                .x = round_rect->rect.tl.x + (rect2_width(&round_rect->rect) / 2),
                .y = round_rect->rect.tl.y + (rect2_height(&round_rect->rect) / 2),
            };
        }
        case SHAPE_CIRCLE: {
            circle2_t *circle = (circle2_t *)shape->data;
            return circle->center;
        }
        case SHAPE_ELLIPSE: {
            ellipse2_t *ellipse = (ellipse2_t *)shape->data;
            return ellipse->center;
        }
        case SHAPE_TRIANGLE: {
            triangle2_t *triangle = (triangle2_t *)shape->data;
            return pt2_div(pt2_add(triangle->p0, pt2_add(triangle->p1, triangle->p2)), 3);
        }
        case SHAPE_LINE: {
            line2_t *line = (line2_t *)shape->data;
            return pt2_div(pt2_add(line->start, line->end), 2);
        }
        case SHAPE_POLYGON: {
            polygon2_t *polygon = (polygon2_t *)shape->data;
            pt2_t ptl = polygon->pts[0];
            pt2_t pbr = polygon->pts[0];
            for (int i = 1; i < polygon->pt_count; i++) {
                ptl.x = min16(ptl.x, polygon->pts[i].x);
                ptl.y = min16(ptl.y, polygon->pts[i].y);
                pbr.x = max16(pbr.x, polygon->pts[i].x);
                pbr.y = max16(pbr.y, polygon->pts[i].y);
            }
            return pt2_div(pt2_add(ptl, pbr), 2);
        }
        case SHAPE_SQUARE: {
            square2_t *square = (square2_t *)shape->data;
            return square->center;
        }
        case SHAPE_BOUNDS: {
            bounds2_t *bounds = (bounds2_t *)shape->data;
            return pt2_div(pt2_add_size(bounds->pos, bounds->size), 2);
        }
        default:
            return (pt2_t){0, 0};
    }
}

#endif


//======== FLOATING-POINT SHAPES ========//
#if OS_CAPS(CORE_MATH2DF)


//======== SHAPE ========//
bounds2f_t shape_get_boundsf(shape_t *shape) {
    // TODO: verify all of these are correct
    if (shape->data == NULL) {
        return (bounds2f_t){
            .pos = { 0, 0 },
            .size = { 0, 0 }
        };
    }
    
    switch (shape->type) {
        case SHAPE_RECT:
            return rect2f_to_bounds2f((rect2f_t *)shape->data);
        case SHAPE_ROUND_RECT:
            return rect2f_to_bounds2f(&((round_rect2f_t *)shape->data)->rect);
        case SHAPE_CIRCLE:
            circle2f_t *circle = (circle2f_t *)shape->data;
            return (bounds2f_t){
                .pos = circle->center,
                .size = VECTOR2(circle->radius * 2, circle->radius * 2)
            };
        case SHAPE_ELLIPSE:
            ellipse2f_t *ellipse = (ellipse2f_t *)shape->data;
            return (bounds2f_t){
                .pos = vector2_sub2(ellipse->center, VECTOR2(ellipse->radius.x, ellipse->radius.y)),
                .size = VECTOR2(ellipse->radius.x * 2, ellipse->radius.y * 2),
                .anchor = ANCHOR_TOP_LEFT
            };
        case SHAPE_TRIANGLE:
            triangle2f_t *triangle = (triangle2f_t *)shape->data;
            vector2_t ttl = {
                .x = minf(triangle->p0.x, minf(triangle->p1.x, triangle->p2.x)),
                .y = minf(triangle->p0.y, minf(triangle->p1.y, triangle->p2.y))
            };
            vector2_t tbr = {
                .x = maxf(triangle->p0.x, maxf(triangle->p1.x, triangle->p2.x)),
                .y = maxf(triangle->p0.y, maxf(triangle->p1.y, triangle->p2.y))
            };
            return (bounds2f_t){
                .pos = vector2_div1(vector2_add2(ttl, tbr), 2),
                .size = vector2_sub2(tbr, ttl)
            };
        case SHAPE_LINE:
            line2f_t *line = (line2f_t *)shape->data;
            return (bounds2f_t){
                .pos = vector2_div1(vector2_add2(line->start, line->end), 2),
                .size = vector2_sub2(line->end, line->start)
            };
        case SHAPE_POLYGON:
            polygon2f_t *polygon = (polygon2f_t *)shape->data;
            vector2_t ptl = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            vector2_t pbr = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            for (int i = 1; i < polygon->pt_count; i++) {
                ptl.x = minf(ptl.x, polygon->pts[i].x);
                ptl.y = minf(ptl.y, polygon->pts[i].y);
                pbr.x = maxf(pbr.x, polygon->pts[i].x);
                pbr.y = maxf(pbr.y, polygon->pts[i].y);
            }
            return (bounds2f_t){
                .pos = vector2_div1(vector2_add2(ptl, pbr), 2),
                .size = vector2_sub2(pbr, ptl)
            };
        case SHAPE_SQUARE:
            square2f_t *square = (square2f_t *)shape->data;
            return (bounds2f_t){
                .pos = square->center,
                .size = VECTOR2(square->size, square->size)
            };
        case SHAPE_BOUNDS:
            return *(bounds2f_t *)shape->data;
        default:
            error(CODE_UNIMPLEMENTED, "shape_get_bounds: unimplemented shape_type: %u", shape->type);
            return (bounds2f_t){ {0, 0}, {0, 0}, ANCHOR_TOP_LEFT };
    }
}

rect2f_t shape_get_rectf(shape_t *shape) {
    bounds2f_t bounds = shape_get_boundsf(shape);
    return bounds2f_to_rect2f(&bounds);
}

code_t shape_offsetf(shape_t *shape, vector2_t offset) {
    switch (shape->type) {
        case SHAPE_RECT:
            rect2f_t *rect = (rect2f_t *)shape->data;
            rect->tl = vector2_add2(rect->tl, offset);
            rect->br = vector2_add2(rect->br, offset);
            break;
        case SHAPE_ROUND_RECT:
            round_rect2f_t *rrect = (round_rect2f_t *)shape->data;
            rrect->rect.tl = vector2_add2(rrect->rect.tl, offset);
            rrect->rect.br = vector2_add2(rrect->rect.br, offset);
            break;
        case SHAPE_CIRCLE:
            circle2f_t *circle = (circle2f_t *)shape->data;
            circle->center = vector2_add2(circle->center, offset);
            break;
        case SHAPE_ELLIPSE:
            ellipse2f_t *ellipse = (ellipse2f_t *)shape->data;
            ellipse->center = vector2_add2(ellipse->center, offset);
            break;
        case SHAPE_TRIANGLE:
            triangle2f_t *triangle = (triangle2f_t *)shape->data;
            triangle->p0 = vector2_add2(triangle->p0, offset);
            triangle->p1 = vector2_add2(triangle->p1, offset);
            triangle->p2 = vector2_add2(triangle->p2, offset);
            break;
        case SHAPE_LINE:
            line2f_t *line = (line2f_t *)shape->data;
            line->start = vector2_add2(line->start, offset);
            line->end = vector2_add2(line->end, offset);
            break;
        case SHAPE_POLYGON:
            polygon2f_t *polygon = (polygon2f_t *)shape->data;
            for (int i = 0; i < polygon->pt_count; i++) {
                polygon->pts[i] = vector2_add2(polygon->pts[i], offset);
            }
            break;
        case SHAPE_SQUARE:
            square2f_t *square = (square2f_t *)shape->data;
            square->center = vector2_add2(square->center, offset);
            break;
        case SHAPE_BOUNDS:
            bounds2f_t *bounds = (bounds2f_t *)shape->data;
            bounds->pos = vector2_add2(bounds->pos, offset);
            break;
        default:
            return error(CODE_UNIMPLEMENTED, "shape_offset: unimplemented shape_type: %u", shape->type);
    }
    return CODE_SUCCESS;
}

code_t shape_resizef(shape_t *shape, vector2_t new_size) {
    if (shape->precision != SHAPE_PRECISION_FLOAT32) {
        return error(CODE_INVALID_ARGS, "shape_resizef: only float32 precision is supported, must call appropriate shape resize for precision: %u", shape->precision);
    }

    switch (shape->type) {
        case SHAPE_RECT:
            rect2f_t *rect = (rect2f_t *)shape->data;
            rect->br = (vector2_t){
                .x = rect->tl.x + new_size.x,
                .y = rect->tl.y + new_size.y
            };
            break;
        case SHAPE_ROUND_RECT:
            round_rect2f_t *rrect = (round_rect2f_t *)shape->data;
            rrect->rect.br = (vector2_t){
                .x = rrect->rect.tl.x + new_size.x,
                .y = rrect->rect.tl.y + new_size.y
            };
            break;
        case SHAPE_CIRCLE:
            circle2f_t *circle = (circle2f_t *)shape->data;
            circle->radius = max16(new_size.x, new_size.y) / 2.0f;
            break;
        case SHAPE_ELLIPSE:
            ellipse2f_t *ellipse = (ellipse2f_t *)shape->data;
            ellipse->radius = vector2_div1(new_size, 2.0f);
            break;
        case SHAPE_TRIANGLE:
            //TODO: resize triangle
            // triangle2_t *triangle = (triangle2_t *)shape->data;
            // vector2_t ttl = {
            //     .x = min16(triangle->p0.x, min16(triangle->p1.x, triangle->p2.x)),
            //     .y = min16(triangle->p0.y, min16(triangle->p1.y, triangle->p2.y))
            // };
            // vector2_t tbr = {
            //     .x = max16(triangle->p0.x, max16(triangle->p1.x, triangle->p2.x)),
            //     .y = max16(triangle->p0.y, max16(triangle->p1.y, triangle->p2.y))
            // };

            return error(CODE_UNIMPLEMENTED, "shape_resizef: unimplemented shape_type: %u", shape->type);
        case SHAPE_LINE:
            line2f_t *line = (line2f_t *)shape->data;
            // rect2_t temp_rect = rect2(line->start.x, line->start.y, line->end.x, line->end.y);
            shape_t rect_shape = {
                .data = &rect,
                .type = SHAPE_RECT
            };

            shape_resizef(&rect_shape, new_size);

            line->start = rect->tl;
            line->end = rect->br;
            break;
        case SHAPE_POLYGON:
            polygon2f_t *polygon = (polygon2f_t *)shape->data;
            vector2_t ptl = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            vector2_t pbr = {
                .x = polygon->pts[0].x,
                .y = polygon->pts[0].y
            };
            for (int i = 1; i < polygon->pt_count; i++) {
                ptl.x = minf(ptl.x, polygon->pts[i].x);
                ptl.y = minf(ptl.y, polygon->pts[i].y);
                pbr.x = maxf(pbr.x, polygon->pts[i].x);
                pbr.y = maxf(pbr.y, polygon->pts[i].y);
            }
            //TODO: resize triangle
            break;
        case SHAPE_SQUARE:
            square2f_t *square = (square2f_t *)shape->data;
            square->size = vector2_mag(new_size);
            break;
        case SHAPE_BOUNDS:
            bounds2f_t *bounds = (bounds2f_t *)shape->data;
            bounds->size = new_size;
            break;
        default:
            return error(CODE_UNIMPLEMENTED, "shape_bounds: unimplemented shape_type: %u", shape->type);
    }
    return CODE_SUCCESS;
}


vector2_t shape_get_centerf(shape_t *shape) {
    if_not_try(__validate_shapef(shape)) {
        return (vector2_t){0, 0};
    }

    switch (shape->type) {
        case SHAPE_RECT: {
            rect2f_t *rect = (rect2f_t *)shape->data;
            return (vector2_t) {
                .x = rect->tl.x + (rect2f_width(rect) / 2),
                .y = rect->tl.y + (rect2f_height(rect) / 2),
            };
        }
        case SHAPE_ROUND_RECT: {
            round_rect2f_t *round_rect = (round_rect2f_t *)shape->data;
            return (vector2_t) {
                .x = round_rect->rect.tl.x + (rect2f_width(&round_rect->rect) / 2),
                .y = round_rect->rect.tl.y + (rect2f_height(&round_rect->rect) / 2),
            };
        }
        case SHAPE_CIRCLE: {
            circle2f_t *circle = (circle2f_t *)shape->data;
            return circle->center;
        }
        case SHAPE_ELLIPSE: {
            ellipse2f_t *ellipse = (ellipse2f_t *)shape->data;
            return ellipse->center;
        }
        case SHAPE_TRIANGLE: {
            triangle2f_t *triangle = (triangle2f_t *)shape->data;
            return vector2_div1(vector2_add2(triangle->p0, vector2_add2(triangle->p1, triangle->p2)), 3.0f);
        }
        case SHAPE_LINE: {
            line2f_t *line = (line2f_t *)shape->data;
            return vector2_div1(vector2_add2(line->start, line->end), 2.0f);
        }
        case SHAPE_POLYGON: {
            polygon2f_t *polygon = (polygon2f_t *)shape->data;
            vector2_t ptl = polygon->pts[0];
            vector2_t pbr = polygon->pts[0];
            for (int i = 1; i < polygon->pt_count; i++) {
                ptl.x = minf(ptl.x, polygon->pts[i].x);
                ptl.y = minf(ptl.y, polygon->pts[i].y);
                pbr.x = maxf(pbr.x, polygon->pts[i].x);
                pbr.y = maxf(pbr.y, polygon->pts[i].y);
            }
            return vector2_div1(vector2_add2(ptl, pbr), 2.0f);
        }
        case SHAPE_SQUARE: {
            square2f_t *square = (square2f_t *)shape->data;
            return square->center;
        }
        case SHAPE_BOUNDS: {
            bounds2f_t *bounds = (bounds2f_t *)shape->data;
            return vector2_div1(vector2_add2(bounds->pos, bounds->size), 2.0f);
        }
        default:
            return (vector2_t){0, 0};
    }
}



#endif

#endif