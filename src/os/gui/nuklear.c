

// #ifdef NK_IMPLEMENTATION
// #undef NK_IMPLEMENTATION
// #endif

#ifdef NK_IMPLEMENTATION
#undef NK_IMPLEMENTATION
#endif
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_STANDARD_BOOL
#define NK_INCLUDE_DEFAULT_FONT
#define NK_INCLUDE_COMMAND_USERDATA



// ### Dependencies
// Function    | Description
// ------------|---------------------------------------------------------------
// NK_ASSERT   | If you don't define this, nuklear will use <assert.h> with assert().
// NK_MEMSET   | You can define this to 'memset' or your own memset implementation replacement. If not nuklear will use its own version.
// NK_MEMCPY   | You can define this to 'memcpy' or your own memcpy implementation replacement. If not nuklear will use its own version.
// NK_INV_SQRT | You can define this to your own inverse sqrt implementation replacement. If not nuklear will use its own slow and not highly accurate version.
// NK_SIN      | You can define this to 'sinf' or your own sine implementation replacement. If not nuklear will use its own approximation implementation.
// NK_COS      | You can define this to 'cosf' or your own cosine implementation replacement. If not nuklear will use its own approximation implementation.
// NK_STRTOD   | You can define this to `strtod` or your own string to double conversion implementation replacement. If not defined nuklear will use its own imprecise and possibly unsafe version (does not handle nan or infinity!).
// NK_DTOA     | You can define this to `dtoa` or your own double to string conversion implementation replacement. If not defined nuklear will use its own imprecise and possibly unsafe version (does not handle nan or infinity!).
// NK_VSNPRINTF| If you define `NK_INCLUDE_STANDARD_VARARGS` as well as `NK_INCLUDE_STANDARD_IO` and want to be safe define this to `vsnprintf` on compilers supporting later versions of C or C++. By default nuklear will check for your stdlib version in C as well as compiler version in C++. if `vsnprintf` is available it will define it to `vsnprintf` directly. If not defined and if you have older versions of C or C++ it will be defined to `vsprintf` which is unsafe.


#define NK_MEMSET(_dst, _b, _size) mem->set(_dst, _b, _size)
#define NK_MEMCPY(_dst, _src, _size) mem->cpy(_dst, _src, _size)
#define NK_INV_SQRT(_n) inv_sqrt(_n)
#define NK_SIN(_n) sin(_n)
#define NK_COS(_n) cos(_n)
#define NK_VSNPRINTF(_dst, _size, _fmt, ...) vsnprintf(_dst, _size, _fmt, __VA_ARGS__)
#define NK_STRTOD(_str, _endptr) strtod(_str, _endptr)
#define NK_FLOAT_PRECISION 0.00000000000001

#ifndef NK_DTOA
extern char *nk_dtoa(char *s, double n);
#define NK_DTOA nk_dtoa
#endif



#include "t3/gui/nuklear.h"


// enum nk_command_type {
//     NK_COMMAND_NOP,
//     NK_COMMAND_SCISSOR,
//     NK_COMMAND_LINE,
//     NK_COMMAND_CURVE,
//     NK_COMMAND_RECT,
//     NK_COMMAND_RECT_FILLED,
//     NK_COMMAND_RECT_MULTI_COLOR,
//     NK_COMMAND_CIRCLE,
//     NK_COMMAND_CIRCLE_FILLED,
//     NK_COMMAND_ARC,
//     NK_COMMAND_ARC_FILLED,
//     NK_COMMAND_TRIANGLE,
//     NK_COMMAND_TRIANGLE_FILLED,
//     NK_COMMAND_POLYGON,
//     NK_COMMAND_POLYGON_FILLED,
//     NK_COMMAND_POLYLINE,
//     NK_COMMAND_TEXT,
//     NK_COMMAND_IMAGE,
//     NK_COMMAND_CUSTOM
// };

static color_t __nuklear_color_convert(struct nk_color color) {
    return RGBA(color.r, color.g, color.b, color.a);
}

static pt2_t __vec2pt(struct nk_vec2i *vector) {
    return (pt2_t){
        .x = vector->x,
        .y = vector->y
    };
}

static pt2_t __vecs2pts(struct nk_vec2i *vector) {
    return (pt2_t){
        .x = vector->x,
        .y = vector->y
    };
}

code_t nuklear_init(nuklear_interface_t *interface) {
    interface->canvas = NULL;
}

code_t nuklear_draw(struct nk_context *ctx, canvas_t *canvas) {
    const struct nk_command *cmd = 0;
    nk_foreach(cmd, ctx) {
        switch (cmd->type) {
            case NK_COMMAND_LINE:
                struct nk_command_line *line = (struct nk_command_line *)cmd;
                canvas_draw_line(canvas, line->begin.x, line->begin.y, line->end.x, line->end.y, __nuklear_color_convert(line->color), line->line_thickness);
                break;
            case NK_COMMAND_RECT:
                struct nk_command_rect *rect = (struct nk_command_rect *)cmd;
                if (rect->rounding > 0) {
                    canvas_draw_round_rect(canvas, rect->x, rect->y, rect->w, rect->h, rect->rounding, __nuklear_color_convert(rect->color), rect->line_thickness);
                } else {
                    canvas_draw_rect(canvas, rect->x, rect->y, rect->w, rect->h, __nuklear_color_convert(rect->color), rect->line_thickness);
                }
                break;
            case NK_COMMAND_RECT_FILLED:
                struct nk_command_rect_filled *rect_filled = (struct nk_command_rect_filled *)cmd;
                if (rect_filled->rounding > 0) {
                    canvas_fill_round_rect(canvas, rect_filled->x, rect_filled->y, rect_filled->w, rect_filled->h, rect_filled->rounding, __nuklear_color_convert(rect_filled->color));
                } else {
                    canvas_fill_rect(canvas, rect_filled->x, rect_filled->y, rect_filled->w, rect_filled->h, __nuklear_color_convert(rect_filled->color));
                }
                break;
            case NK_COMMAND_ARC:
                struct nk_command_arc *arc = (struct nk_command_arc *)cmd;
                canvas_draw_arc(canvas, arc->cx, arc->cy, arc->r, arc->a[0], arc->a[1], __nuklear_color_convert(arc->color), arc->line_thickness);
                break;
            case NK_COMMAND_ARC_FILLED:
                struct nk_command_arc_filled *arc_filled = (struct nk_command_arc_filled *)cmd;
                canvas_fill_arc(canvas, arc_filled->cx, arc_filled->cy, arc_filled->r, arc_filled->a[0], arc_filled->a[1], __nuklear_color_convert(arc_filled->color));
                break;
            case NK_COMMAND_CIRCLE:
                struct nk_command_circle *circle = (struct nk_command_circle *)cmd;
                canvas_draw_circle(canvas, circle->x, circle->y, circle->w, __nuklear_color_convert(circle->color), circle->line_thickness);
                break;
            case NK_COMMAND_CIRCLE_FILLED:
                struct nk_command_circle_filled *circle_filled = (struct nk_command_circle_filled *)cmd;
                canvas_fill_circle(canvas, circle_filled->x, circle_filled->y, circle_filled->w, __nuklear_color_convert(circle_filled->color));
                break;
            case NK_COMMAND_TRIANGLE:
                struct nk_command_triangle *triangle = (struct nk_command_triangle *)cmd;
                canvas_draw_triangle(canvas, triangle->a.x, triangle->a.y, triangle->b.x, triangle->b.y, triangle->c.x, triangle->c.y, __nuklear_color_convert(triangle->color), triangle->line_thickness);
                break;
            case NK_COMMAND_TRIANGLE_FILLED:
                struct nk_command_triangle_filled *triangle_filled = (struct nk_command_triangle_filled *)cmd;
                canvas_fill_triangle(canvas, triangle_filled->a.x, triangle_filled->a.y, triangle_filled->b.x, triangle_filled->b.y, triangle_filled->c.x, triangle_filled->c.y, __nuklear_color_convert(triangle_filled->color));
                break;
            case NK_COMMAND_POLYGON:
                struct nk_command_polygon *polygon = (struct nk_command_polygon *)cmd;
                canvas_draw_polygon(canvas, (pt2_t *)polygon->points, polygon->point_count, __nuklear_color_convert(polygon->color), polygon->line_thickness);
                break;
            case NK_COMMAND_POLYGON_FILLED:
                struct nk_command_polygon_filled *polygon_filled = (struct nk_command_polygon_filled *)cmd;
                canvas_fill_polygon(canvas, (pt2_t *)polygon_filled->points, polygon_filled->point_count, __nuklear_color_convert(polygon_filled->color));
                break;
            case NK_COMMAND_POLYLINE:
                struct nk_command_polyline *polyline = (struct nk_command_polyline *)cmd;
                canvas_draw_polyline(canvas, (pt2_t *)polyline->points, polyline->point_count, __nuklear_color_convert(polyline->color), polyline->line_thickness);
                break;
            case NK_COMMAND_TEXT:
                struct nk_command_text *text = (struct nk_command_text *)cmd;
                color_t bg_color = __nuklear_color_convert(text->background);
                canvas_draw_text(canvas, text->x, text->y, 
                    text->string, __nuklear_color_convert(text->foreground), 
                    &bg_color, font_get_default(), text->height, NULL);
                break;
            case NK_COMMAND_IMAGE:
                struct nk_command_image *image = (struct nk_command_image *)cmd;
                canvas_draw_image(canvas, image->x, image->y, image->w, image->h, image->img, __nuklear_color_convert(image->col));
                break;
            case NK_COMMAND_CUSTOM:
                struct nk_command_custom *custom = (struct nk_command_custom *)cmd;
                custom->callback(canvas, custom->x, custom->y, custom->w, custom->h, custom->callback_data);
                break;
            default:
                break;    
        }
    }
}



// char* nk_dtoa(char *s, double n) {
//     int useExp = 0;
//     int digit = 0, m = 0, m1 = 0;
//     char *c = s;
//     int neg = 0;

//     NK_ASSERT(s);
//     if (!s) return 0;

//     if (n == 0.0) {
//         s[0] = '0'; s[1] = '\0';
//         return s;
//     }

//     neg = (n < 0);
//     if (neg) n = -n;

//     /* calculate magnitude */
//     m = nk_log10(n);
//     useExp = (m >= 14 || (neg && m >= 9) || m <= -9);
//     if (neg) *(c++) = '-';

//     /* set up for scientific notation */
//     if (useExp) {
//         if (m < 0)
//            m -= 1;
//         n = n / (double)nk_pow(10.0, m);
//         m1 = m;
//         m = 0;
//     }
//     if (m < 1.0) {
//         m = 0;
//     }

//     /* convert the number */
//     while (n > NK_FLOAT_PRECISION || m >= 0) {
//         double weight = nk_pow(10.0, m);
//         if (weight > 0) {
//             double t = (double)n / weight;
//             digit = nk_ifloord(t);
//             n -= ((double)digit * weight);
//             *(c++) = (char)('0' + (char)digit);
//         }
//         if (m == 0 && n > 0)
//             *(c++) = '.';
//         m--;
//     }

//     if (useExp) {
//         /* convert the exponent */
//         int i, j;
//         *(c++) = 'e';
//         if (m1 > 0) {
//             *(c++) = '+';
//         } else {
//             *(c++) = '-';
//             m1 = -m1;
//         }
//         m = 0;
//         while (m1 > 0) {
//             *(c++) = (char)('0' + (char)(m1 % 10));
//             m1 /= 10;
//             m++;
//         }
//         c -= m;
//         for (i = 0, j = m-1; i<j; i++, j--) {
//             /* swap without temporary */
//             c[i] ^= c[j];
//             c[j] ^= c[i];
//             c[i] ^= c[j];
//         }
//         c += m;
//     }
//     *(c) = '\0';
//     return s;
// }