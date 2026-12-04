

#ifdef NK_IMPLEMENTATION
#undef NK_IMPLEMENTATION
#endif


#include "t3_common.h"
#include "t3/core/log.h"
#include "t3/gui/theme.h"
#include "t3/gui/immediate.h"
#include "t3/gui/nuklear.h"
#include "t3/gui/input.h"
#include "t3/containers/pool.h"


#if OS_CAPS(GUI_NUKLEAR)

#define NUKLEAR_DRAW_DEBUG 0

static bool __nuklear_initialized = false;
static pool_t __user_font_pool;
static struct nk_context *__nk_ctx = NULL;

static color_t __nuklear_color_convert(struct nk_color color) {
    return RGBA(color.r, color.g, color.b, color.a);
}

static bool __nuklear_color_equals(struct nk_color *color1, struct nk_color *color2) {
    return (color1->r == color2->r && color1->g == color2->g && color1->b == color2->b && color1->a == color2->a);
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

#define RECT2NK(rect) nk_rect(rect.tl.x, rect.tl.y, rect2_width(&rect), rect2_height(&rect))

void *__nk_alloc(nk_handle hnd, void *ptr, nk_size size) {
    nuklear_interface_t *nuke = hnd.ptr;

    if (&nuke->ctx != __nk_ctx) {
        if (ptr != NULL) {
            error(CODE_ERROR, "attempting to realloc %d bytes of memory at %p for a different nuklear context. %p does not match %p", size, ptr, &nuke->ctx, __nk_ctx);
        } else {
            error(CODE_ERROR, "attempting to alloc %d bytes for a different nuklear context. %p does not match %p", size, &nuke->ctx, __nk_ctx);
        }
        return NULL;
    }
    
    if (ptr != NULL) {
        // nuklear doesn't appear to zero out memory on realloc, so we rely on mem->realloc0 to handle it.
        return mem->realloc0(ptr, size);
    } else {
        // nuklear zeroes out this initial allocation on it's own
        return mem->alloc(size);
    }
}

void __nk_free(nk_handle hnd, void *ptr) {
    nuklear_interface_t *nuke = hnd.ptr;
    if (&nuke->ctx != __nk_ctx) {
        error(CODE_ERROR, "attempting to free memory at %p for a different nuklear context. %p does not match %p", ptr, &nuke->ctx, __nk_ctx);
        return;
    }
    mem->free(ptr);
}

static code_t __nuklear_begin_scene(gui_scene_immediate_t *scene) {
    validate(scene != NULL);
    validate(scene->base.engine != NULL);
    validate(scene->base.engine->canvas != NULL);
    
    nuklear_interface_t *iface = scene->iface->base.impl;
    // iface->ctx.style.window.fixed_background = nk_style_item_color(nk_rgba(0, 0, 0, 255));
    // nk_style_push_style_item(&iface->ctx, &iface->ctx.style.window.fixed_background, nk_style_item_color(nk_rgba(0, 0, 0, 0)));
    if (!nk_begin(&iface->ctx, scene->base.name, RECT2NK(scene->base.engine->canvas->surface->rect), NK_WINDOW_NO_SCROLLBAR)) {
        return error(CODE_ERROR, "failed to begin nuklear scene");
    }
    // nk_style_pop_style_item(&iface->ctx);
    return CODE_SUCCESS;
}

static code_t __nuklear_update_scene(gui_scene_immediate_t *scene) {
    nuklear_scene_t *self = scene->base.impl;
    if (self->iface->handle_input != NULL && self->base.base.engine->input_mgr != NULL) {
        nk_input_begin(&self->iface->ctx);
        code_t result = self->iface->handle_input(self->iface, self->base.base.engine->input_mgr, self);
        nk_input_end(&self->iface->ctx);
        if (FAILURE) {
            return error(result, "failed to handle input for scene: %s", scene->base.name);
        }
    }
    if (self->update != NULL) {
        return self->update(self);
    } else {
        return CODE_UNHANDLED;
    }
}

static code_t __nuklear_draw_scene(gui_scene_immediate_t *scene) {
    nuklear_scene_t *self = scene->base.impl;
    if (self->draw != NULL) {
        // if (scene->base.engine->user_callbacks.on_before_scene_draw != NULL) {
        //     try_fail(scene->base.engine->user_callbacks.on_before_scene_draw(&scene->base));
        // }

        try_fail(self->draw(self));

        return CODE_SUCCESS;
    } else {
        return error(CODE_NULL_REF, "nuklear draw handler is NULL for scene: %s", scene->base.name);
    }
}

static code_t __nuklear_end_scene(gui_scene_immediate_t *scene) {
    gui_scene_immediate_t *parent = scene->base.impl;
    nuklear_scene_t *self = scene->base.impl;
    nk_end(&self->iface->ctx);
    nuklear_draw(&self->iface->ctx, self->iface->canvas);

    // if (scene->base.engine->user_callbacks.on_after_scene_draw != NULL) {
    //     try_fail(scene->base.engine->user_callbacks.on_after_scene_draw(&scene->base));
    // }
    
    nk_clear(&self->iface->ctx);
    return CODE_SUCCESS;
}


static float __nuklear_measure_text(nk_handle hnd, float h, const char* text, int len) {
    font_t *font = hnd.ptr;
    return font->measure_text(font, NULL, 0, 0, text, h, len).width;
}

static code_t __nuklear_update_input(gui_engine_t *gui, gui_input_mgr_t *input_mgr) {
    if (gui == NULL || input_mgr == NULL) {
        return error(CODE_NULL_REF, "__nuklear_update_input: gui or input_mgr is NULL");
    }
}

NK_API struct nk_context *nk_get_current_context(void) {
    if (!__nuklear_initialized || __nk_ctx == NULL) {
        error(CODE_UNINITIALIZED, "nuklear_get_current_context: nuklear is not initialized or context is NULL");
        return NULL;
    }
    return __nk_ctx;
}

static void __nuklear_dispose(gui_interface_t *interface) {
    if (interface == NULL) {
        return;
    } 

    nuklear_interface_t *nuke = (nuklear_interface_t *)interface->impl;
    if (__nk_ctx == NULL) {
        error(CODE_NULL_REF, "nuklear_dispose: nuklear context is NULL");
    } else if (&nuke->ctx != __nk_ctx) {
        error(CODE_ERROR, "nuklear_dispose: nuklear context mismatch");
    } else {
        // only free the context if the global context is set, and it matches the global context,
        // otherwise we might have never initialized it and end up freeing an invalid context
        nk_free(__nk_ctx);
        __nk_ctx = NULL;
    }
}

code_t nuklear_init(nuklear_interface_t *interface, canvas_t *canvas, nuklear_input_fn handle_input) {
    if (!__nuklear_initialized) {
        return CODE_UNINITIALIZED;
    }
    if (__nk_ctx != NULL) {
        return error(CODE_ALREADY_INITIALIZED, "nuklear_init: nuklear context already initialized, only one may be active at a time");
    }
    
    validate(interface != NULL);
    validate(canvas != NULL);
    
    interface->alloc.alloc = __nk_alloc;
    interface->alloc.free = __nk_free;
    interface->alloc.userdata.ptr = interface;
    interface->handle_input = handle_input;

    interface->base.base.impl_type = GUI_IMPL_NUKLEAR;
    interface->base.base.mode = GUI_MODE_IMMEDIATE;
    interface->base.base.impl = interface;
    // interface->base.begin_scene = __nuklear_begin_scene;
    // interface->base.update_scene = __nuklear_update_scene;
    // interface->base.end_scene = __nuklear_end_scene;
    // interface->base.draw_scene = __nuklear_draw_scene;

    gui_interface_immediate_init(&interface->base, __nuklear_begin_scene, __nuklear_update_scene, 
        __nuklear_draw_scene, __nuklear_end_scene);
    
    interface->base.base.dispose = __nuklear_dispose;
    interface->base.base.dispose = __nuklear_dispose;

    font_t *default_font = canvas_get_default_font(canvas);
    if (default_font == NULL) {
        return error(CODE_NULL_REF, "nuklear_init: no default font set");
    }

    // set the global context to this interface's context
    // need to set this before init so that alloc functions can 
    // verify that any allocations are for the correct context
    __nk_ctx = &interface->ctx;

    interface->usr_font.height = DEFAULT_FONT_SIZE; // default_font->get_height(default_font, 1);
    interface->usr_font.width = __nuklear_measure_text;
    interface->usr_font.userdata.ptr = (void *)default_font;
    if (!nk_init(&interface->ctx, &interface->alloc, &interface->usr_font)) {
        __nk_ctx = NULL;
        return error(CODE_ERROR, "failed to initialize nuklear");
    }
    interface->ctx.userdata.ptr = interface;
    // TODO: this global context assumes we will never run multiple nuklear contexts simultaneously
    // on a multi-display device this may not be the case... not sure if this limitation was
    // arbitrary, or enforced by the nuklear library itself.
    __nk_ctx = &interface->ctx;

    nuklear_set_theme(&interface->ctx, COLOR_THEME_DARK);
    
    return nuklear_set_canvas(interface, canvas);
}

struct nk_color color_channels_to_nk(color_channels_t *channels) {
    // TODO: can we just cast it? they have the same layout
    struct nk_color nk_color = {
        .r = channels->r,
        .g = channels->g,
        .b = channels->b,
        .a = channels->a
    };
    return nk_color;
}

struct nk_color color_to_nk(color_t color, color_mode_t color_mode) {
    color_channels_t channels;
    color_get_channels(&color, color_mode, &channels);
    return color_channels_to_nk(&channels);
}

color_t color_from_nk(struct nk_color nk_color, color_mode_t color_mode) {
    color_channels_t color = {
        .r = nk_color.r,
        .g = nk_color.g,
        .b = nk_color.b,
        .a = nk_color.a
    };
    color_t result;
    return color_channels_convert(&color, color_mode, &result);
}

const struct nk_user_font *nk_peek_font(struct nk_context *ctx) {
    nuklear_interface_t *interface = ctx->userdata.ptr;
    if (interface->ctx.stacks.fonts.head > 0) {
        return *interface->ctx.stacks.fonts.elements[interface->ctx.stacks.fonts.head - 1].address;
    } else {
        return ctx->style.font;
    }
}

bool nk_push_font(struct nk_context *ctx, font_t *font) {
    nuklear_interface_t *interface = ctx->userdata.ptr;
    struct nk_user_font *nk_font = pool_take(&__user_font_pool);
    const struct nk_user_font *current_font = nk_peek_font(ctx);
    font_size_t font_size;

    if (font->font_family->fixed_size) {
        font_size = font_get_fixed_size(font);
    } else {
        font_size = current_font == NULL ? DEFAULT_FONT_SIZE : current_font->height;
    }

    nk_font->height = font->get_height(font, font_size);
    nk_font->width = __nuklear_measure_text;
    nk_font->userdata.ptr = (void *)font;
    if (nk_style_push_font(ctx, nk_font)) {
        return true;
        // if (font->font_family->fixed_size) {
        //     return nk_push_font_size(ctx, font_get_fixed_size(font));
        // } else {
        //     return true;
        // }
    } else {
        pool_return(&__user_font_pool, nk_font);
        error(CODE_ERROR, "nk_push_font: failed to push font: %s", debug_name_get(font));
        return false;
    }
}

bool nk_pop_font(struct nk_context *ctx) {
    struct nk_user_font *nk_font = (struct nk_user_font *)ctx->style.font;
    font_t *font = (font_t *)nk_font->userdata.ptr;
    pool_return(&__user_font_pool, nk_font);

    if (nk_style_pop_font(ctx)) {
        return true;
        // if (font->font_family->fixed_size) {
        //     return nk_push_font_size(ctx, font_get_fixed_size(font));
        // } else {
        //     return true;
        // }
    } else {
        pool_return(&__user_font_pool, nk_font);
        error(CODE_ERROR, "nk_pop_font: failed to pop font: %s", debug_name_get(font));
        return false;
    }
}

bool nk_push_font_size(struct nk_context *ctx, font_size_t size) {
    nuklear_interface_t *interface = ctx->userdata.ptr;
    struct nk_user_font *font = pool_take(&__user_font_pool);
    const struct nk_user_font *current_font = nk_peek_font(ctx);

    font->height = size;
    font->width = __nuklear_measure_text;
    font->userdata.ptr = current_font == NULL ? (void *)canvas_get_default_font(interface->canvas) : current_font->userdata.ptr;
    return nk_style_push_font(ctx, font);
}

bool nk_pop_font_size(struct nk_context *ctx) {
    struct nk_user_font *font = (struct nk_user_font *)ctx->style.font;
    pool_return(&__user_font_pool, font);
    return nk_style_pop_font(ctx);
}

code_t nuklear_set_canvas(nuklear_interface_t *interface, canvas_t *canvas) {
    // TODO: should canvas be stored? or user is required to bass in on each draw call?
    // or both? which takes priority, the argument or the field?
    interface->canvas = canvas;
    return CODE_SUCCESS;
}


static code_t __gui_scene_enter(gui_scene_t *scene) {
    gui_scene_immediate_t *parent = scene->impl;
    nuklear_scene_t *self = parent->base.impl;
    if (self->on_enter != NULL) {
        return self->on_enter(self);
    }
    return CODE_UNHANDLED;
}

static code_t __gui_scene_exit(gui_scene_t *scene) {
    gui_scene_immediate_t *parent = scene->impl;
    nuklear_scene_t *self = parent->base.impl;
    if (__nk_ctx != NULL) {
        __nk_ctx->input.selected_widget_id = -1;
        __nk_ctx->input.prev_selected_widget_id = -1;
    }
    if (self->on_exit != NULL) {
        return self->on_exit(self);
    }
    return CODE_UNHANDLED;
}

static code_t __gui_scene_update(gui_scene_t *scene) {
    gui_scene_immediate_t *self = scene->impl;
    try_fail_seq(
        self->iface->begin_scene(self),
        self->iface->update_scene(self)
    );
    return CODE_SUCCESS;
}

static code_t __gui_scene_draw(gui_scene_t *scene) {
    gui_scene_immediate_t *self = scene->impl;
    canvas_clear(scene->engine->canvas);
    try(self->iface->draw_scene(self));
    // end_scene needs to be called regardless of draw success
    // otherwise nuklear will become unresponsive
    code_t result = self->iface->end_scene(self);
    if (FAILURE) {
        return result;
    }
    return result;
}

static code_t __gui_scene_dispose(gui_scene_t *scene) {
    gui_scene_immediate_t *self = scene->impl;
    // TODO: anything needed here? user callback?
    return CODE_UNHANDLED;
}

static gui_input_handler_result_t __gui_scene_handle_input(gui_scene_t *scene, gui_input_mgr_t *input_mgr) {
    gui_scene_immediate_t *parent = scene->impl;
    nuklear_scene_t *self = parent->base.impl;
    validate(self != NULL);
    validate(self->iface != NULL);

    if (self->handle_input != NULL) {
        return self->handle_input(self->iface, input_mgr, self);
    }
    return GUI_INPUT_HANDLER_RESULT_UNHANDLED;
}

code_t nuklear_scene_init(nuklear_scene_t *self, nuklear_interface_t *interface, char *name, nuklear_scene_config_t *config) {
    validate(self != NULL);
    validate(interface != NULL);
    validate(name != NULL); // TODO: is name important? should it be optional? maybe if we can change scene by name or it is used for debugging

    self->iface = interface;
    self->update = config->update_handler;
    self->draw = config->draw_handler;
    self->on_enter = config->scene_enter_handler;
    self->on_exit = config->scene_exit_handler;
    self->on_dispose = config->scene_dispose_handler;
    self->handle_input = config->scene_input_handler;
    self->base.base.impl = self;

    gui_scene_config_t base_config = GUI_SCENE_CONFIG();
    base_config.gui_type = GUI_IMPL_NUKLEAR;
    base_config.theme = config->theme;
    base_config.on_scene_enter = __gui_scene_enter;
    base_config.on_scene_exit = __gui_scene_exit;
    base_config.on_scene_update = __gui_scene_update;
    base_config.on_scene_draw = __gui_scene_draw;
    base_config.on_scene_dispose = __gui_scene_dispose;

    if (self->handle_input != NULL) {
        base_config.on_scene_handle_input = __gui_scene_handle_input;
    }

    return gui_scene_immediate_init(&self->base, &interface->base, name, &base_config);
}

#if NUKLEAR_DRAW_DEBUG
#define DRAW_DEBUG(format, ...) debug("nuklear_draw: " format, ##__VA_ARGS__)
#else
#define DRAW_DEBUG(format, ...)
#endif

code_t nuklear_draw(struct nk_context *ctx, canvas_t *canvas) {
    nuklear_interface_t *iface = ctx->userdata.ptr;
    if (canvas == NULL) {
        if (iface->canvas == NULL) {
            return error(CODE_NULL_REF, "nuklear_draw: no canvas provided or set on nuklear_interface");
        } else {
            canvas = iface->canvas;
        }
    }
        
    const struct nk_command *cmd = 0;
    nk_foreach(cmd, ctx) {
        switch (cmd->type) {
            case NK_COMMAND_LINE:
                struct nk_command_line *line = (struct nk_command_line *)cmd;
                DRAW_DEBUG("drawing line: %d, %d, %d, %d", line->begin.x, line->begin.y, line->end.x, line->end.y);
                canvas_draw_line(canvas, line->begin.x, line->begin.y, line->end.x, line->end.y, __nuklear_color_convert(line->color), line->line_thickness);
                break;
            case NK_COMMAND_CURVE:
                struct nk_command_curve *curve = (struct nk_command_curve *)cmd;
                DRAW_DEBUG("drawing curve: %d, %d, %d, %d, %d, %d, %d, %d", curve->begin.x, curve->begin.y, curve->ctrl[0].x, curve->ctrl[0].y, curve->ctrl[1].x, curve->ctrl[1].y, curve->end.x, curve->end.y);
                canvas_draw_curve(canvas, __vec2pt(&curve->begin), __vec2pt(&curve->ctrl[0]), 
                    __vec2pt(&curve->ctrl[1]), __vec2pt(&curve->end), __nuklear_color_convert(curve->color), 
                    curve->line_thickness);
                break;
            case NK_COMMAND_SCISSOR:
                struct nk_command_scissor *scissor = (struct nk_command_scissor *)cmd;
                DRAW_DEBUG("setting scissor: %d, %d, %d, %d", scissor->x, scissor->y, scissor->w, scissor->h);
                canvas_set_scissor(canvas, scissor->x, scissor->y, scissor->w, scissor->h);
                break;
            case NK_COMMAND_RECT:
                struct nk_command_rect *rect = (struct nk_command_rect *)cmd;
                if (rect->rounding > 0) {
                    DRAW_DEBUG("drawing round rect: %d, %d, %d, %d, r=%d", rect->x, rect->y, rect->w, rect->h, rect->rounding);
                    canvas_draw_round_rect(canvas, rect->x, rect->y, rect->w, rect->h, rect->rounding, __nuklear_color_convert(rect->color), rect->line_thickness);
                } else {
                    DRAW_DEBUG("drawing rect: %d, %d, %d, %d", rect->x, rect->y, rect->w, rect->h);
                    canvas_draw_rect(canvas, rect->x, rect->y, rect->w, rect->h, __nuklear_color_convert(rect->color), rect->line_thickness);
                }
                break;
            case NK_COMMAND_RECT_MULTI_COLOR:
                struct nk_command_rect_multi_color *rect_multi_color = (struct nk_command_rect_multi_color *)cmd;
                DRAW_DEBUG("drawing multi color rect: %d, %d, %d, %d", rect_multi_color->x, rect_multi_color->y, rect_multi_color->w, rect_multi_color->h);
                canvas_fill_rect(canvas, rect_multi_color->x, rect_multi_color->y, 
                    rect_multi_color->w, rect_multi_color->h, __nuklear_color_convert(rect_multi_color->top));
                break;
            case NK_COMMAND_RECT_FILLED:
                struct nk_command_rect_filled *rect_filled = (struct nk_command_rect_filled *)cmd;
                if (rect_filled->rounding > 0) {
                    DRAW_DEBUG("filling round rect: %d, %d, %d, %d, r=%d", rect_filled->x, rect_filled->y, rect_filled->w, rect_filled->h, rect_filled->rounding);
                    canvas_fill_round_rect(canvas, rect_filled->x, rect_filled->y, rect_filled->w, rect_filled->h, rect_filled->rounding, __nuklear_color_convert(rect_filled->color));
                } else {
                    DRAW_DEBUG("filling rect: %d, %d, %d, %d", rect_filled->x, rect_filled->y, rect_filled->w, rect_filled->h);
                    canvas_fill_rect(canvas, rect_filled->x, rect_filled->y, rect_filled->w, rect_filled->h, __nuklear_color_convert(rect_filled->color));
                }
                break;
            case NK_COMMAND_ARC:
                struct nk_command_arc *arc = (struct nk_command_arc *)cmd;
                DRAW_DEBUG("drawing arc: %d, %d, %d, %f, %f", arc->cx, arc->cy, arc->r, arc->a[0], arc->a[1]);
                canvas_draw_arc(canvas, arc->cx, arc->cy, arc->r, arc->a[0], arc->a[1], __nuklear_color_convert(arc->color), arc->line_thickness);
                break;
            case NK_COMMAND_ARC_FILLED:
                struct nk_command_arc_filled *arc_filled = (struct nk_command_arc_filled *)cmd;
                DRAW_DEBUG("filling arc: %d, %d, %d, %f, %f", arc_filled->cx, arc_filled->cy, arc_filled->r, arc_filled->a[0], arc_filled->a[1]);
                canvas_fill_arc(canvas, arc_filled->cx, arc_filled->cy, arc_filled->r, arc_filled->a[0], arc_filled->a[1], __nuklear_color_convert(arc_filled->color));
                break;
            case NK_COMMAND_CIRCLE:
                struct nk_command_circle *circle = (struct nk_command_circle *)cmd;
                DRAW_DEBUG("drawing circle: %d, %d, %d", circle->x, circle->y, circle->w);
                canvas_draw_circle(canvas, circle->x, circle->y, circle->w, __nuklear_color_convert(circle->color), circle->line_thickness);
                break;
            case NK_COMMAND_CIRCLE_FILLED:
                struct nk_command_circle_filled *circle_filled = (struct nk_command_circle_filled *)cmd;
                DRAW_DEBUG("filling circle: %d, %d, %d", circle_filled->x, circle_filled->y, circle_filled->w);
                canvas_fill_circle(canvas, circle_filled->x, circle_filled->y, circle_filled->w, __nuklear_color_convert(circle_filled->color));
                break;
            case NK_COMMAND_TRIANGLE:
                struct nk_command_triangle *triangle = (struct nk_command_triangle *)cmd;
                DRAW_DEBUG("drawing triangle: %d, %d, %d, %d, %d, %d", triangle->a.x, triangle->a.y, triangle->b.x, triangle->b.y, triangle->c.x, triangle->c.y);
                canvas_draw_triangle(canvas, triangle->a.x, triangle->a.y, triangle->b.x, triangle->b.y, triangle->c.x, triangle->c.y, __nuklear_color_convert(triangle->color), triangle->line_thickness);
                break;
            case NK_COMMAND_TRIANGLE_FILLED:
                struct nk_command_triangle_filled *triangle_filled = (struct nk_command_triangle_filled *)cmd;
                DRAW_DEBUG("filling triangle: %d, %d, %d, %d, %d, %d", triangle_filled->a.x, triangle_filled->a.y, triangle_filled->b.x, triangle_filled->b.y, triangle_filled->c.x, triangle_filled->c.y);
                canvas_fill_triangle(canvas, triangle_filled->a.x, triangle_filled->a.y, triangle_filled->b.x, triangle_filled->b.y, triangle_filled->c.x, triangle_filled->c.y, __nuklear_color_convert(triangle_filled->color));
                break;
            case NK_COMMAND_POLYGON:
                struct nk_command_polygon *polygon = (struct nk_command_polygon *)cmd;
                DRAW_DEBUG("drawing polygon: %d points", polygon->point_count);
                canvas_draw_polygon(canvas, (pt2_t *)polygon->points, polygon->point_count, __nuklear_color_convert(polygon->color), polygon->line_thickness);
                break;
            case NK_COMMAND_POLYGON_FILLED:
                struct nk_command_polygon_filled *polygon_filled = (struct nk_command_polygon_filled *)cmd;
                DRAW_DEBUG("filling polygon: %d points", polygon_filled->point_count);
                canvas_fill_polygon(canvas, (pt2_t *)polygon_filled->points, polygon_filled->point_count, __nuklear_color_convert(polygon_filled->color));
                break;
            case NK_COMMAND_POLYLINE:
                struct nk_command_polyline *polyline = (struct nk_command_polyline *)cmd;
                DRAW_DEBUG("drawing polyline: %d points", polyline->point_count);
                canvas_draw_polyline(canvas, (pt2_t *)polyline->points, polyline->point_count, __nuklear_color_convert(polyline->color), polyline->line_thickness);
                break;
            case NK_COMMAND_TEXT:
                struct nk_command_text *text = (struct nk_command_text *)cmd;
                DRAW_DEBUG("drawing text: %d, %d, %s", text->x, text->y, text->string);
                color_t *bg_color = NULL;
                
                // ignore bg_color if it is the same as the window background, because this
                // will have already been drawn on the canvas and it would be redundant
                if (!__nuklear_color_equals(&text->background, &ctx->style.window.background)) {
                    *bg_color = __nuklear_color_convert(text->background);
                }

                font_t *font = text->font->userdata.ptr;
                if (font == NULL) {
                    font = font_get_default();
                    if (font == NULL) {
                        return error(CODE_NULL_REF, "nuklear_draw: no font provided or set on nuklear_interface and unable to determine default");
                    }
                }
                // font_size_t font_size = font->get_font_size(font, text->height);
                canvas_draw_text(canvas, text->x, text->y, 
                    text->string, __nuklear_color_convert(text->foreground), 
                    bg_color, font, text->height, NULL);
                break;
            case NK_COMMAND_IMAGE:
                struct nk_command_image *image = (struct nk_command_image *)cmd;
                DRAW_DEBUG("drawing image: %d, %d, %d, %d", image->x, image->y, image->w, image->h);
                // TODO: image drawing
                // canvas_draw_image(canvas, image->x, image->y, image->w, image->h, image->img, __nuklear_color_convert(image->col));
                break;
            case NK_COMMAND_CUSTOM:
                struct nk_command_custom *custom = (struct nk_command_custom *)cmd;
                DRAW_DEBUG("drawing custom command: x=%d, y=%d, w=%d, h=%d", custom->x, custom->y, custom->w, custom->h);
                custom->callback(canvas, custom->x, custom->y, custom->w, custom->h, custom->callback_data);
                break;
            case NK_COMMAND_NOP:
            default:
                break;    
        }
    }
}



/********* DEPENDENCY IMPLEMENTATIONS *********/


char* nk_dtoa(char *s, double n) {
    int useExp = 0;
    int digit = 0, m = 0, m1 = 0;
    char *c = s;
    int neg = 0;

    NK_ASSERT(s);
    if (!s) return 0;

    if (n == 0.0) {
        s[0] = '0'; s[1] = '\0';
        return s;
    }

    neg = (n < 0);
    if (neg) n = -n;

    /* calculate magnitude */
    m = (int)log10(n);
    useExp = (m >= 14 || (neg && m >= 9) || m <= -9);
    if (neg) *(c++) = '-';

    /* set up for scientific notation */
    if (useExp) {
        if (m < 0) {
            m -= 1;
        }
        n = n / (double)pow(10.0, (double)m);
        m1 = m;
        m = 0;
    }
    if (m < 1.0) {
        m = 0;
    }

    /* convert the number */
    while (n > NK_FLOAT_PRECISION || m >= 0) {
        double weight = pow(10.0, (double)m);
        if (weight > 0) {
            double t = (double)n / weight;
            digit = (int)floor(t);
            n -= ((double)digit * weight);
            *(c++) = (char)('0' + (char)digit);
        }
        if (m == 0 && n > 0)
            *(c++) = '.';
        m--;
    }

    if (useExp) {
        /* convert the exponent */
        int i, j;
        *(c++) = 'e';
        if (m1 > 0) {
            *(c++) = '+';
        } else {
            *(c++) = '-';
            m1 = -m1;
        }
        m = 0;
        while (m1 > 0) {
            *(c++) = (char)('0' + (char)(m1 % 10));
            m1 /= 10;
            m++;
        }
        c -= m;
        for (i = 0, j = m-1; i<j; i++, j--) {
            /* swap without temporary */
            c[i] ^= c[j];
            c[j] ^= c[i];
            c[i] ^= c[j];
        }
        c += m;
    }
    *(c) = '\0';
    return s;
}


float nk_atan(float x) {
    return atanf(x);

//     /* ./lolremez --progress --float -d 9 -r "0:pi*2" "atan(x)" */
//     float u = -1.0989005e-05f;
//     NK_ASSERT(x >= 0.0f && "TODO support negative floats");
//     u = u * x + 0.00034117949f;
//     u = u * x + -0.0044932296f;
//     u = u * x + 0.032596264f;
//     u = u * x + -0.14088021f;
//     u = u * x + 0.36040401f;
//     u = u * x + -0.47017866f;
//     u = u * x + 0.00050198776f;
//     u = u * x + 1.0077682f;
//     u = u * x + -0.0004765437f;
//     return u;
// }

// float nk_atan2(float y, float x) {
//     float ax = NK_ABS(x), ay = NK_ABS(y);
//     /* 0 = +y +x    1 = -y +x
//        2 = +y -x    3 = -y -x */
//     nk_uint signs = (y < 0) | ((x < 0) << 1);

//     float a;
//     if(y == 0.0 && x == 0.0) return 0.0f;
//     a = (ay > ax)
//         ? NK_PI_HALF - NK_ATAN(ax / ay)
//         : NK_ATAN(ay / ax);

//     switch(signs){
//         case 0: return a;
//         case 1: return -a;
//         case 2: return -a + NK_PI;
//         case 3: return a - NK_PI;
//     }
//     return 0.0f; /* prevents warning */
}

// double nk_pow(double x, int n) {
//     return pow(x, (double)n);
// }

// int nk_ifloord(double x) {
//     return (int)floor(x);
// }

// int nk_ifloorf(float x) {
//     return (int)floorf(x);
// }

// int nk_iceilf(float x) {
//     return (int)ceilf(x);
// }

// int nk_log10(double n) {
//     return (int)log10(n);
// }

// float nk_roundf(float x) {
//     return roundf(x);
// }



void nuklear_set_theme(struct nk_context *ctx, color_theme_t theme) {
    struct nk_color table[NK_COLOR_COUNT];
    if (theme == COLOR_THEME_WHITE) {
        table[NK_COLOR_TEXT] = nk_rgba(70, 70, 70, 255);
        table[NK_COLOR_WINDOW] = nk_rgba(175, 175, 175, 255);
        table[NK_COLOR_HEADER] = nk_rgba(175, 175, 175, 255);
        table[NK_COLOR_BORDER] = nk_rgba(0, 0, 0, 255);
        table[NK_COLOR_BUTTON] = nk_rgba(185, 185, 185, 255);
        table[NK_COLOR_BUTTON_HOVER] = nk_rgba(170, 170, 170, 255);
        table[NK_COLOR_BUTTON_ACTIVE] = nk_rgba(160, 160, 160, 255);
        table[NK_COLOR_TOGGLE] = nk_rgba(150, 150, 150, 255);
        table[NK_COLOR_TOGGLE_HOVER] = nk_rgba(120, 120, 120, 255);
        table[NK_COLOR_TOGGLE_CURSOR] = nk_rgba(175, 175, 175, 255);
        table[NK_COLOR_SELECT] = nk_rgba(190, 190, 190, 255);
        table[NK_COLOR_SELECT_ACTIVE] = nk_rgba(175, 175, 175, 255);
        table[NK_COLOR_SLIDER] = nk_rgba(190, 190, 190, 255);
        table[NK_COLOR_SLIDER_CURSOR] = nk_rgba(80, 80, 80, 255);
        table[NK_COLOR_SLIDER_CURSOR_HOVER] = nk_rgba(70, 70, 70, 255);
        table[NK_COLOR_SLIDER_CURSOR_ACTIVE] = nk_rgba(60, 60, 60, 255);
        table[NK_COLOR_PROPERTY] = nk_rgba(175, 175, 175, 255);
        table[NK_COLOR_EDIT] = nk_rgba(150, 150, 150, 255);
        table[NK_COLOR_EDIT_CURSOR] = nk_rgba(0, 0, 0, 255);
        table[NK_COLOR_COMBO] = nk_rgba(175, 175, 175, 255);
        table[NK_COLOR_CHART] = nk_rgba(160, 160, 160, 255);
        table[NK_COLOR_CHART_COLOR] = nk_rgba(45, 45, 45, 255);
        table[NK_COLOR_CHART_COLOR_HIGHLIGHT] = nk_rgba( 255, 0, 0, 255);
        table[NK_COLOR_SCROLLBAR] = nk_rgba(180, 180, 180, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR] = nk_rgba(140, 140, 140, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR_HOVER] = nk_rgba(150, 150, 150, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = nk_rgba(160, 160, 160, 255);
        table[NK_COLOR_TAB_HEADER] = nk_rgba(180, 180, 180, 255);
        nk_style_from_table(ctx, table);
    } else if (theme == COLOR_THEME_RED) {
        table[NK_COLOR_TEXT] = nk_rgba(190, 190, 190, 255);
        table[NK_COLOR_WINDOW] = nk_rgba(30, 33, 40, 215);
        table[NK_COLOR_HEADER] = nk_rgba(181, 45, 69, 220);
        table[NK_COLOR_BORDER] = nk_rgba(51, 55, 67, 255);
        table[NK_COLOR_BUTTON] = nk_rgba(181, 45, 69, 255);
        table[NK_COLOR_BUTTON_HOVER] = nk_rgba(190, 50, 70, 255);
        table[NK_COLOR_BUTTON_ACTIVE] = nk_rgba(195, 55, 75, 255);
        table[NK_COLOR_TOGGLE] = nk_rgba(51, 55, 67, 255);
        table[NK_COLOR_TOGGLE_HOVER] = nk_rgba(45, 60, 60, 255);
        table[NK_COLOR_TOGGLE_CURSOR] = nk_rgba(181, 45, 69, 255);
        table[NK_COLOR_SELECT] = nk_rgba(51, 55, 67, 255);
        table[NK_COLOR_SELECT_ACTIVE] = nk_rgba(181, 45, 69, 255);
        table[NK_COLOR_SLIDER] = nk_rgba(51, 55, 67, 255);
        table[NK_COLOR_SLIDER_CURSOR] = nk_rgba(181, 45, 69, 255);
        table[NK_COLOR_SLIDER_CURSOR_HOVER] = nk_rgba(186, 50, 74, 255);
        table[NK_COLOR_SLIDER_CURSOR_ACTIVE] = nk_rgba(191, 55, 79, 255);
        table[NK_COLOR_PROPERTY] = nk_rgba(51, 55, 67, 255);
        table[NK_COLOR_EDIT] = nk_rgba(51, 55, 67, 225);
        table[NK_COLOR_EDIT_CURSOR] = nk_rgba(190, 190, 190, 255);
        table[NK_COLOR_COMBO] = nk_rgba(51, 55, 67, 255);
        table[NK_COLOR_CHART] = nk_rgba(51, 55, 67, 255);
        table[NK_COLOR_CHART_COLOR] = nk_rgba(170, 40, 60, 255);
        table[NK_COLOR_CHART_COLOR_HIGHLIGHT] = nk_rgba( 255, 0, 0, 255);
        table[NK_COLOR_SCROLLBAR] = nk_rgba(30, 33, 40, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR] = nk_rgba(64, 84, 95, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR_HOVER] = nk_rgba(70, 90, 100, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = nk_rgba(75, 95, 105, 255);
        table[NK_COLOR_TAB_HEADER] = nk_rgba(181, 45, 69, 220);
        nk_style_from_table(ctx, table);
    } else if (theme == COLOR_THEME_BLUE) {
        table[NK_COLOR_TEXT] = nk_rgba(20, 20, 20, 255);
        table[NK_COLOR_WINDOW] = nk_rgba(202, 212, 214, 215);
        table[NK_COLOR_HEADER] = nk_rgba(137, 182, 224, 220);
        table[NK_COLOR_BORDER] = nk_rgba(140, 159, 173, 255);
        table[NK_COLOR_BUTTON] = nk_rgba(137, 182, 224, 255);
        table[NK_COLOR_BUTTON_HOVER] = nk_rgba(142, 187, 229, 255);
        table[NK_COLOR_BUTTON_ACTIVE] = nk_rgba(147, 192, 234, 255);
        table[NK_COLOR_TOGGLE] = nk_rgba(177, 210, 210, 255);
        table[NK_COLOR_TOGGLE_HOVER] = nk_rgba(182, 215, 215, 255);
        table[NK_COLOR_TOGGLE_CURSOR] = nk_rgba(137, 182, 224, 255);
        table[NK_COLOR_SELECT] = nk_rgba(177, 210, 210, 255);
        table[NK_COLOR_SELECT_ACTIVE] = nk_rgba(137, 182, 224, 255);
        table[NK_COLOR_SLIDER] = nk_rgba(177, 210, 210, 255);
        table[NK_COLOR_SLIDER_CURSOR] = nk_rgba(137, 182, 224, 245);
        table[NK_COLOR_SLIDER_CURSOR_HOVER] = nk_rgba(142, 188, 229, 255);
        table[NK_COLOR_SLIDER_CURSOR_ACTIVE] = nk_rgba(147, 193, 234, 255);
        table[NK_COLOR_PROPERTY] = nk_rgba(210, 210, 210, 255);
        table[NK_COLOR_EDIT] = nk_rgba(210, 210, 210, 225);
        table[NK_COLOR_EDIT_CURSOR] = nk_rgba(20, 20, 20, 255);
        table[NK_COLOR_COMBO] = nk_rgba(210, 210, 210, 255);
        table[NK_COLOR_CHART] = nk_rgba(210, 210, 210, 255);
        table[NK_COLOR_CHART_COLOR] = nk_rgba(137, 182, 224, 255);
        table[NK_COLOR_CHART_COLOR_HIGHLIGHT] = nk_rgba( 255, 0, 0, 255);
        table[NK_COLOR_SCROLLBAR] = nk_rgba(190, 200, 200, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR] = nk_rgba(64, 84, 95, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR_HOVER] = nk_rgba(70, 90, 100, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = nk_rgba(75, 95, 105, 255);
        table[NK_COLOR_TAB_HEADER] = nk_rgba(156, 193, 220, 255);
        nk_style_from_table(ctx, table);
    } else if (theme == COLOR_THEME_DARK) {
        table[NK_COLOR_TEXT] = nk_rgba(210, 210, 210, 255);
        table[NK_COLOR_WINDOW] = nk_rgba(57, 67, 71, 215);
        table[NK_COLOR_HEADER] = nk_rgba(51, 51, 56, 220);
        table[NK_COLOR_BORDER] = nk_rgba(46, 46, 46, 255);
        table[NK_COLOR_BUTTON] = nk_rgba(48, 83, 111, 255);
        table[NK_COLOR_BUTTON_HOVER] = nk_rgba(58, 93, 121, 255);
        table[NK_COLOR_BUTTON_ACTIVE] = nk_rgba(63, 98, 126, 255);
        table[NK_COLOR_TOGGLE] = nk_rgba(50, 58, 61, 255);
        table[NK_COLOR_TOGGLE_HOVER] = nk_rgba(45, 53, 56, 255);
        table[NK_COLOR_TOGGLE_CURSOR] = nk_rgba(48, 83, 111, 255);
        table[NK_COLOR_SELECT] = nk_rgba(57, 67, 61, 255);
        table[NK_COLOR_SELECT_ACTIVE] = nk_rgba(48, 83, 111, 255);
        table[NK_COLOR_SLIDER] = nk_rgba(50, 58, 61, 255);
        table[NK_COLOR_SLIDER_CURSOR] = nk_rgba(48, 83, 111, 245);
        table[NK_COLOR_SLIDER_CURSOR_HOVER] = nk_rgba(53, 88, 116, 255);
        table[NK_COLOR_SLIDER_CURSOR_ACTIVE] = nk_rgba(58, 93, 121, 255);
        table[NK_COLOR_PROPERTY] = nk_rgba(50, 58, 61, 255);
        table[NK_COLOR_EDIT] = nk_rgba(50, 58, 61, 225);
        table[NK_COLOR_EDIT_CURSOR] = nk_rgba(210, 210, 210, 255);
        table[NK_COLOR_COMBO] = nk_rgba(50, 58, 61, 255);
        table[NK_COLOR_CHART] = nk_rgba(50, 58, 61, 255);
        table[NK_COLOR_CHART_COLOR] = nk_rgba(48, 83, 111, 255);
        table[NK_COLOR_CHART_COLOR_HIGHLIGHT] = nk_rgba(255, 0, 0, 255);
        table[NK_COLOR_SCROLLBAR] = nk_rgba(50, 58, 61, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR] = nk_rgba(48, 83, 111, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR_HOVER] = nk_rgba(53, 88, 116, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = nk_rgba(58, 93, 121, 255);
        table[NK_COLOR_TAB_HEADER] = nk_rgba(48, 83, 111, 255);
        nk_style_from_table(ctx, table);
    } else {
        nk_style_default(ctx);
    }
}


static void __nuklear_init(void *args) {
    if (__nuklear_initialized) return;
    __nuklear_initialized = true;

    pool_config_t pool_cfg = POOL_CONFIG();
    pool_cfg.init_capacity = 5;
    pool_cfg.item_init.prealloc = true;
    pool_cfg.item_type.datatype = DATATYPE_OBJECT;
    pool_cfg.item_type.size_hint = sizeof(struct nk_user_font);
    try(pool_init(&__user_font_pool, &pool_cfg));
}

STARTUP_TASK(__nuklear_init, SET_PRIORITY(PRIORITY_DEFAULT, -20), NULL);


#endif