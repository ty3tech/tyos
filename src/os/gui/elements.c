#include "t3/core/log.h"
#include "t3/gui/core.h"
#include "t3/gui/elements.h"
#include "t3/containers/hashtable.h"


#if GUI_MODE_DEFAULT == GUI_MODE_RETAINED
#if OS_CAPS(GUI_ELEMENTS)


gui_interface_elements_t gui_interface_elements_inst;
idgen_t __element_idgen;
// idgen_t __element_type_idgen[ELEMENT_TYPE_COUNT];
len_t __element_type_counts[ELEMENT_TYPE_COUNT];
// static hashtable_t __element_ids;



// const gui_params_t gui_params_def = {
//     .element_type = ELEMENT_TYPE_BASE,
//     .name = NULL,
//     .parent = NULL,
//     .scene = NULL,
//     .draw = NULL,
//     .update = NULL,
//     .dispose = NULL,
//     .is_visible = true,
//     .style = {
//         // .bg_color = NULL,
//         .border = {
//             .style = LINE_STYLE_NONE,
//             // .size = (spacing_t){}
//         },
//         .display = GUI_STYLE_DISPLAY_INITIAL,
//         .position = GUI_STYLE_POSITION_STATIC,
//         // .left = 0,
//         // .top = 0,
//         // .width = 0,
//         // .height = 0,
//     }
// };

// const label_params_t label_params_def = {
//     .base = gui_params_def,
//     .font = &ascii_font,
//     .font_size = 1,
//     .text_wrap = TEXT_WRAP_NONE,
//     .text_color = {
//         .color32 = 0xffffffff,
//     }
// };

// const container_params_t container_params_def = {
//     .base = gui_params_def,
//     .impl = NULL,
// };

// const shape_params_t shape_params_def = {
//     .base = container_params_def,
//     .shape = {
//         .type = SHAPE_RECT,
//         .data = NULL
//     },
// };




static id32_t __get_element_id(gui_element_type_t type) {
    return idgen_next(&__element_idgen);
}

static const char *__get_element_type_name(gui_element_type_t type) {
    switch (type) {
        case ELEMENT_TYPE_BASE:
            return "base";
        case ELEMENT_TYPE_CONTAINER:
            return "container";
        case ELEMENT_TYPE_SHAPE:
            return "shape";
        case ELEMENT_TYPE_LABEL:
            return "label";
        case ELEMENT_TYPE_SLIDER:
            return "slider";
        default:
            return "unknown";
    }
}


//======== GUI_BORDER ========//
gui_border_t gui_border_uniform(dim_t size, color_t color, border_placement_t placement, line_style_t style) {
    return (gui_border_t) {
        .size = spacing_uniform(size),
        .color = color,
        .placement = placement,
        .style = style,
    };
}


static gui_style_display_t __gui_element_initial_display(gui_element_type_t elem_type) {
    switch (elem_type) {
        case ELEMENT_TYPE_BASE:
            return GUI_STYLE_DISPLAY_BLOCK;
        case ELEMENT_TYPE_CONTAINER:
            return GUI_STYLE_DISPLAY_BLOCK;
        case ELEMENT_TYPE_SHAPE:
            return GUI_STYLE_DISPLAY_BLOCK; // inline or block for shapes? normally used as containers?
        case ELEMENT_TYPE_LABEL:
            return GUI_STYLE_DISPLAY_INLINE;
        case ELEMENT_TYPE_SLIDER:
            return GUI_STYLE_DISPLAY_BLOCK;
        default:
            error(CODE_UNIMPLEMENTED, "unimplemented element type: %u", elem_type);
            return GUI_STYLE_DISPLAY_NONE;
    }
}


//======== GUI_ELEMENT ========//
static gui_style_display_t __gui_element_get_display_mode(gui_element_t *self) {
    if (self->style.display == GUI_STYLE_DISPLAY_INITIAL) {
        return __gui_element_initial_display(self->element_type);
    } else {
        return self->style.display;
    }
}

static void __gui_element_invalidate(gui_element_t *self) {
    gui_scene_elements_t *scene = self->scene;
    self->is_valid = false;
    scene->base.is_valid = false;
}

static void __gui_element_prop_changed(event_args_t *eargs) {
    __gui_element_invalidate((gui_element_t *)eargs->state);
}

static void __gui_element_add_prop(gui_element_t *self, prop_t *prop, event_handler_t callback) {
    if (prop != NULL) {
        event_subscribe(&prop->value_changed, callback ? callback : __gui_element_prop_changed, self);
    }
}

static void __gui_element_on_scene_changed(gui_element_t *self, gui_scene_elements_t *scene) {
    self->scene = scene;
    if (scene->base.base.theme != NULL) {
        if (self->apply_theme != NULL) {
            self->apply_theme(self, scene->base.base.theme);
        }
    }
}

static void __gui_element_apply_theme(gui_element_t *elem, gui_theme_t *theme) {
    elem->is_valid = false;
}

static void __gui_element_calc_dimensions(gui_element_t *self) {
    self->size.content = self->measure_content(self);
    self->size.outer = (size2_t){
        .width = spacing_horizontal_size(&self->style.margin),
        .height = spacing_vertical_size(&self->style.margin),
    };
    self->size.inner = (size2_t){
        .width = spacing_horizontal_size(&self->style.padding),
        .height = spacing_vertical_size(&self->style.padding),
    };

    self->spacing.inner = (spacing_t){
        .top = self->style.padding.top,
        .right = self->style.padding.right,
        .bottom = self->style.padding.bottom,
        .left = self->style.padding.left,
    };
    self->spacing.outer = (spacing_t){
        .top = self->style.margin.top,
        .right = self->style.margin.right,
        .bottom = self->style.margin.bottom,
        .left = self->style.margin.left,
    };
    
    if (self->style.border.style != LINE_STYLE_NONE) {
        if (self->style.border.placement == BORDER_PLACEMENT_OUTER) {
            self->size.outer.width += spacing_horizontal_size(&self->style.border.size);
            self->size.outer.height += spacing_vertical_size(&self->style.border.size);
            self->spacing.outer = spacing_add(self->spacing.outer, self->style.border.size);
        } else if (self->style.border.placement == BORDER_PLACEMENT_INNER) {
            self->size.inner.width += spacing_horizontal_size(&self->style.border.size);
            self->size.inner.height += spacing_vertical_size(&self->style.border.size);
            self->spacing.inner = spacing_add(self->spacing.inner, self->style.border.size);
        } else if (self->style.border.placement == BORDER_PLACEMENT_CENTER) {
            self->size.outer.width += (spacing_horizontal_size(&self->style.border.size)) / 2;
            self->size.outer.height += (spacing_vertical_size(&self->style.border.size)) / 2;
            self->spacing.outer = spacing_add(self->spacing.outer, spacing_div(self->style.border.size, 2));
            self->size.inner.width += (spacing_horizontal_size(&self->style.border.size)) / 2;
            self->size.inner.height += (spacing_vertical_size(&self->style.border.size)) / 2;
            self->spacing.inner = spacing_add(self->spacing.inner, spacing_div(self->style.border.size, 2));
        }
    } 
}

static void __gui_element_calc_layout_size(gui_element_t *self, gui_element_t *prev_sibling, gui_element_t *next_sibling) {
    if (self->style.display == GUI_STYLE_DISPLAY_NONE) {
        // remove from layout and display
        self->bounds = (gui_bounds_t){0};
        return;
    }

    self->calc_dimensions(self);
    bounds2_t parent_bounds = self->parent != NULL ? self->parent->bounds.inner : self->scene->base.base.bounds;
    // self->size.content = self->measure_content(self);
    // self->size.outer = (size2_t){
    //     .width = spacing_horizontal_size(&self->style.margin),
    //     .height = spacing_vertical_size(&self->style.margin),
    // };
    // self->size.inner = (size2_t){
    //     .width = spacing_horizontal_size(&self->style.padding),
    //     .height = spacing_vertical_size(&self->style.padding),
    // };

    // self->spacing.inner = (spacing_t){
    //     .top = self->style.padding.top,
    //     .right = self->style.padding.right,
    //     .bottom = self->style.padding.bottom,
    //     .left = self->style.padding.left,
    // };
    // self->spacing.outer = (spacing_t){
    //     .top = self->style.margin.top,
    //     .right = self->style.margin.right,
    //     .bottom = self->style.margin.bottom,
    //     .left = self->style.margin.left,
    // };
    
    // if (self->style.border.style != LINE_STYLE_NONE) {
    //     if (self->style.border.placement == BORDER_PLACEMENT_OUTER) {
    //         self->size.outer.width += spacing_horizontal_size(&self->style.border.size);
    //         self->size.outer.height += spacing_vertical_size(&self->style.border.size);
    //         self->spacing.outer = spacing_add(self->spacing.outer, self->style.border.size);
    //     } else if (self->style.border.placement == BORDER_PLACEMENT_INNER) {
    //         self->size.inner.width += spacing_horizontal_size(&self->style.border.size);
    //         self->size.inner.height += spacing_vertical_size(&self->style.border.size);
    //         self->spacing.inner = spacing_add(self->spacing.inner, self->style.border.size);
    //     } else if (self->style.border.placement == BORDER_PLACEMENT_CENTER) {
    //         self->size.outer.width += (spacing_horizontal_size(&self->style.border.size)) / 2;
    //         self->size.outer.height += (spacing_vertical_size(&self->style.border.size)) / 2;
    //         self->spacing.outer = spacing_add(self->spacing.outer, spacing_div(self->style.border.size, 2));
    //         self->size.inner.width += (spacing_horizontal_size(&self->style.border.size)) / 2;
    //         self->size.inner.height += (spacing_vertical_size(&self->style.border.size)) / 2;
    //         self->spacing.inner = spacing_add(self->spacing.inner, spacing_div(self->style.border.size, 2));
    //     }
    // } 

    gui_style_display_t display_mode = __gui_element_get_display_mode(self);
    
    if (display_mode == GUI_STYLE_DISPLAY_BLOCK) {
        self->bounds.content.size.width = (self->style.width.has_value ? self->style.width.value : parent_bounds.size.width);
        // self->bounds.content.size.width += self->size.inner.width;
        self->bounds.content.size.width -= self->size.outer.width;
        if (self->bounds.content.size.width < 0) {
            self->bounds.content.size.width = 0;
        }
        
        self->bounds.content.size.height = (self->style.height.has_value ? self->style.height.value : self->size.content.height);
        // outer vertical size should shift the element not shrink it like horizontal
        self->bounds.content.size.height += self->size.inner.height;
        // self->bounds.content.size.height -= self->size.outer.height;
        // if (self->bounds.content.size.height < 0) {
        //     self->bounds.content.size.height = 0;
        // }
    } else if (display_mode == GUI_STYLE_DISPLAY_INLINE || display_mode == GUI_STYLE_DISPLAY_INLINE_BLOCK) {
        // self->bounds.content.size = size2_add(self->size.content, self->size.inner);
        self->bounds.content.size = self->size.content;
    } else {
        error(CODE_UNIMPLEMENTED, "unimplemented display mode: %u", self->style.display);
    }

    self->bounds.inner.size = size2_sub(self->bounds.content.size, self->size.inner);
    self->bounds.outer.size = size2_add(self->bounds.content.size, self->size.outer);
}

static void __gui_element_calc_layout_pos(gui_element_t *self, gui_element_t *prev_sibling, gui_element_t *next_sibling) {
    if (self->style.display == GUI_STYLE_DISPLAY_NONE) {
        // remove from layout and display
        // bounds are already zeroed out in calc_size function
        return;
    }
    
    bounds2_t parent_bounds = self->parent != NULL ? self->parent->bounds.inner : self->scene->base.base.bounds;

    // POSITION calculation based on style props: position, display, x, y
    if (self->style.position == GUI_STYLE_POSITION_ABSOLUTE || self->style.position == GUI_STYLE_POSITION_FIXED) {
        if (self->style.position == GUI_STYLE_POSITION_ABSOLUTE) {
            // absolute position searches for any absolute parentage
            gui_element_t *parent = self->parent;
            while (parent != NULL) {
                if (parent->style.position == GUI_STYLE_POSITION_ABSOLUTE) {
                    parent_bounds = parent->bounds.inner;
                    break;
                }
                parent = parent->parent;
            }

            if (parent != NULL) {
                parent_bounds = parent->bounds.inner;
            }
        }
        
        self->bounds.content.pos.x = parent_bounds.pos.x + 
            (self->style.left.has_value ? self->style.left.value : 0) + 
            self->spacing.outer.left;
        self->bounds.content.pos.y = parent_bounds.pos.y +
            (self->style.top.has_value ? self->style.top.value : 0) + 
            self->spacing.outer.top;
    } else if (self->style.position == GUI_STYLE_POSITION_STATIC || 
        self->style.position == GUI_STYLE_POSITION_RELATIVE) {
        gui_style_display_t display_mode = __gui_element_get_display_mode(self);
        
        if (display_mode == GUI_STYLE_DISPLAY_BLOCK) {
            // Block elements (e.g., <div>, <p>, <section>) can have both height and width attributes set in CSS. 
            // This is because block elements are designed to occupy a full line of text and can have explicit 
            // dimensions specified.

            // TODO: does display block honor top/left values??
            self->bounds.content.pos.x = parent_bounds.pos.x + 
                // (self->style.left.has_value ? self->style.left.value : 0) + 
                self->spacing.outer.left;
            self->bounds.content.pos.y = (prev_sibling ? bounds2_bottom(&prev_sibling->bounds.outer) : parent_bounds.pos.y) + 
                // (self->style.top.has_value ? self->style.top.value : 0) + 
                (self->spacing.outer.top);
        } else if (display_mode == GUI_STYLE_DISPLAY_INLINE || display_mode == GUI_STYLE_DISPLAY_INLINE_BLOCK) {
            // Inline elements (e.g., <span>, <a>) cannot have their height and width attributes set in CSS. 
            // Inline elements are designed to occupy only the space needed for their content and do not 
            // support explicit dimensions
            self->bounds.content.pos.x = (prev_sibling != NULL ? bounds2_right(&prev_sibling->bounds.outer) : parent_bounds.pos.x) + 
                self->spacing.outer.left;
            self->bounds.content.pos.y = (prev_sibling != NULL ? bounds2_top(&prev_sibling->bounds.outer) : parent_bounds.pos.y) + 
                (self->spacing.outer.top);
        } else {
            error(CODE_UNIMPLEMENTED, "unimplemented display mode: %u", display_mode);
        }
        
        if (self->style.position == GUI_STYLE_POSITION_RELATIVE) {
            // relative position is like static position, and then offset by the amount in style
            // however, in CSS this does not affect layout position, only drawing position...
            // if we want to support that, we need another bounds for drawing bounds??
            self->bounds.content.pos.x += self->style.left.has_value ? self->style.left.value : 0;
            self->bounds.content.pos.y += self->style.top.has_value ? self->style.top.value : 0;
        }
    } else {
        error(CODE_UNIMPLEMENTED, "unimplemented position mode: %u", self->style.position);
    }

    if (bounds2_right(&self->bounds.content) > bounds2_right(&parent_bounds)) {
        // if the element overflows the parent bounds, we need to move it to the next line
        if (prev_sibling != NULL) {
            
            self->bounds.content.pos.x = bounds2_left(&parent_bounds) + self->spacing.outer.left;
            self->bounds.content.pos.y = bounds2_bottom(&prev_sibling->bounds.outer) + self->spacing.outer.top;
        } else {
            // if we encounter parent overflow and there is no previous sibling, 
            // do we have to just allow the overflow since it is the only element in the row. 
            // could attempt to truncate content?
        }
    }


    // set other bounds
    self->bounds.inner.pos.x = self->bounds.content.pos.x + self->spacing.inner.left;
    self->bounds.inner.pos.y = self->bounds.content.pos.y + self->spacing.inner.top;

    self->bounds.outer.pos.x = self->bounds.content.pos.x - self->spacing.outer.left;
    self->bounds.outer.pos.y = self->bounds.content.pos.y - self->spacing.outer.top;
}

static size2_t __gui_element_measure_content(gui_element_t *self) {
    size2_t size = { 0 };
    if (self->style.display == GUI_STYLE_DISPLAY_INLINE || GUI_STYLE_DISPLAY_INLINE_BLOCK) {
        size.width = self->style.width.has_value ? self->style.width.value : 0;
        size.height = self->style.height.has_value ? self->style.height.value : 0;
    }
    return size;
}



static void __gui_element_update(gui_element_t *self) {
    // if (self->style.display == GUI_STYLE_DISPLAY_BLOCK) {
    //     self->bounds_abs.size.width = self->parent->bounds_abs.size.width;
    //     self->bounds_abs.pos.x = self->parent->bounds_abs.pos.x + self->parent->style.padding.left;
    //     self->bounds_abs.pos.y = self->parent->bounds_abs.pos.y + self->parent->style.padding.top;
    // } else if (self->style.display == GUI_STYLE_DISPLAY_INLINE) {
    //     self->bounds_abs.size.width = self->bounds_rel.size.width;
    //     self->bounds_abs.size.height = self->bounds_rel.size.height;
    //     self->bounds_abs.pos.x = self->parent->bounds_abs.pos.x + self->parent->style.padding.left + 
    //         self->bounds_rel.pos.x;
    //     self->bounds_abs.pos.y = self->parent->bounds_abs.pos.y + self->parent->style.padding.top +
    //         self->bounds_rel.pos.y;
    // } else {
    //     error(CODE_UNIMPLEMENTED, "unimplemented display mode: %u", self->style.display);
    // }

    // if (self->parent != NULL) {
    //     self->bounds_abs.pos.x = self->bounds_rel.pos.x + self->parent->bounds_abs.pos.x;
    //     self->bounds_abs.pos.y = self->bounds_rel.pos.y + self->parent->bounds_abs.pos.y;
    // }
}

static void __gui_element_draw(gui_element_t *self) {
    if (self->scene == NULL) {
        error(CODE_NULL_REF, "__gui_element_draw: scene is NULL");
        return;
    }
    if (self->scene->base.base.engine->canvas == NULL) {
        error(CODE_NULL_REF, "__gui_element_draw: canvas is NULL");
        return;
    }

    if (self->style.bg_color.has_value) {
        canvas_fill_bounds(self->scene->base.base.engine->canvas, &self->bounds.inner, self->style.bg_color.value);
    }

    if (self->style.border.style != LINE_STYLE_NONE) {
        canvas_draw_border(self->scene->base.base.engine->canvas, &self->bounds.content, &self->style.border.size, 
            self->style.border.placement, self->style.border.style, self->style.border.color);
    }

    self->is_valid = true;
}

void gui_element_init(gui_element_t *self, gui_params_t *params) {
    if (params == NULL) {
        params = &GUI_PARAMS();
    }

    self->id = __get_element_id(params->element_type);
    self->element_type = params->element_type;
    __element_type_counts[params->element_type]++;
    
    self->bounds = (gui_bounds_t){0};

    self->scene = params->scene;
    self->parent = params->parent;
    self->impl = params->impl;
    self->dispose = params->dispose;

    self->draw = params->draw ? params->draw : __gui_element_draw;
    self->update = params->update ? params->update : __gui_element_update;
    self->measure_content = params->measure_content ? params->measure_content : __gui_element_measure_content;
    self->calc_dimensions = params->calc_dimensions ? params->calc_dimensions : __gui_element_calc_dimensions;
    self->calc_layout_size = params->calc_layout_size ? params->calc_layout_size : __gui_element_calc_layout_size;
    self->calc_layout_pos = params->calc_layout_pos ? params->calc_layout_pos : __gui_element_calc_layout_pos;
    self->on_scene_changed = params->on_scene_changed ? params->on_scene_changed : __gui_element_on_scene_changed;
    self->apply_theme = params->apply_theme ? params->apply_theme : __gui_element_apply_theme;

    self->dispose = params->dispose;
    
    self->is_visible = params->is_visible;

    // TODO: alloc here or expect that this is stored on the outer scope?
    // i.e. all the pointer values (bg_color, border, etc.)
    self->style = params->style;

    if (params->name) {
        debug_name_set(self, params->name);
    } else {
        debug_name_setf(self, "%s_%u", __get_element_type_name(params->element_type), self->id);
    }
}




//======== GUI_CONTAINER ========//
static size2_t __gui_container_measure_content(gui_element_t *elem) {
    // TODO: should be the total child size of the container?
    gui_container_t *self = (gui_container_t *)elem->impl;
    return (size2_t){
        .width = rect2_width(&self->child_bounds),
        .height = rect2_height(&self->child_bounds)
    };
}

static void __gui_container_calc_layout_size(gui_element_t *elem, gui_element_t *prev_sibling, gui_element_t *next_sibling) {
    __gui_element_calc_layout_size(elem, prev_sibling, next_sibling);
    
    gui_container_t *self = (gui_container_t *)elem->impl;
    gui_element_t *prev_child = NULL;

    for (int i = 0; i < self->child_count; i++) {
        gui_element_t *child = self->children[i];
        if (child->style.display == GUI_STYLE_DISPLAY_NONE) {
            continue;
        }
        child->calc_layout_size(self->children[i], prev_child, i < self->child_count - 1 ? self->children[i + 1] : NULL);

        if (i == 0 || bounds2_left(&child->bounds.outer) < self->child_bounds.tl.x) {
            self->child_bounds.tl.x = bounds2_left(&child->bounds.outer);
        }
        if (i == 0 ||bounds2_right(&child->bounds.outer) > self->child_bounds.br.x) {
            self->child_bounds.br.x = bounds2_right(&child->bounds.outer);
        }
        if (i == 0 ||bounds2_top(&child->bounds.outer) < self->child_bounds.tl.y) {
            self->child_bounds.tl.y = bounds2_top(&child->bounds.outer);
        }
        if (i == 0 ||bounds2_bottom(&child->bounds.outer) > self->child_bounds.br.y) {
            self->child_bounds.br.y = bounds2_bottom(&child->bounds.outer);
        }

        prev_child = self->children[i];
    }

    __gui_element_calc_layout_size(elem, prev_sibling, next_sibling);
}

static void __gui_container_calc_layout_pos(gui_element_t *elem, gui_element_t *prev_sibling, gui_element_t *next_sibling) {
    __gui_element_calc_layout_pos(elem, prev_sibling, next_sibling);
    
    gui_container_t *self = (gui_container_t *)elem->impl;
    gui_element_t *prev_child = NULL;

    for (int i = 0; i < self->child_count; i++) {
        self->children[i]->calc_layout_pos(self->children[i], prev_child, i < self->child_count - 1 ? self->children[i + 1] : NULL);

        prev_child = self->children[i];
    }
}

static void __gui_container_update(gui_element_t *elem) {
    __gui_element_update(elem);
    
    gui_container_t *self = (gui_container_t *)elem->impl;

    for (int i = 0; i < self->child_count; i++) {
        if (self->children[i]->update != NULL) {
            self->children[i]->update(self->children[i]);
        }
    }
}

static void __gui_container_draw_children(gui_container_t *self) {
    for (int i = 0; i < self->child_count; i++) {
        if (self->children[i]->draw != NULL) {
            self->children[i]->draw(self->children[i]);
        }
    }
}

static void __gui_container_draw(gui_element_t *elem) {
    __gui_element_draw(elem);
    gui_container_t *self = (gui_container_t *)elem->impl;
    __gui_container_draw_children(self);
}

static void __gui_container_on_scene_changed(gui_element_t *elem, gui_scene_elements_t *scene) {
    __gui_element_on_scene_changed(elem, scene);

    gui_container_t *self = (gui_container_t *)elem->impl;
    for (int i = 0; i < self->child_count; i++) {
        if (self->children[i]->on_scene_changed != NULL) {
            self->children[i]->on_scene_changed(self->children[i], scene);
        } else {
            self->children[i]->scene = scene;
        }
    }
}

static void __gui_container_apply_theme(gui_element_t *elem, gui_theme_t *theme) {
    __gui_element_apply_theme(elem, theme);
    
    gui_container_t *self = (gui_container_t *)elem->impl;
    for (int i = 0; i < self->child_count; i++) {
        if (self->children[i]->apply_theme != NULL) {
            self->children[i]->apply_theme(self->children[i], theme);
        }
    }
}

void gui_container_init(gui_container_t *self, container_params_t *params) {
    if (params == NULL) {
        params = &CONTAINER_PARAMS();
    }

    self->elem = &self->base;
    params->base.impl = self;
    if (params->impl == NULL) {
        params->base.element_type = ELEMENT_TYPE_CONTAINER;
    }
    params->base.update = params->base.update ? params->base.update : __gui_container_update;
    params->base.draw = params->base.draw ? params->base.draw : __gui_container_draw;
    params->base.measure_content = params->base.measure_content ? params->base.measure_content : __gui_container_measure_content;
    params->base.calc_layout_size = params->base.calc_layout_size ? params->base.calc_layout_size : __gui_container_calc_layout_size;
    params->base.calc_layout_pos = params->base.calc_layout_pos ? params->base.calc_layout_pos : __gui_container_calc_layout_pos;
    params->base.on_scene_changed = params->base.on_scene_changed ? params->base.on_scene_changed : __gui_container_on_scene_changed;
    
    gui_element_init(&self->base, &params->base);
    self->impl = params->impl;
    self->children = NULL;
    self->child_count = 0;
}

void gui_container_add_child(gui_container_t *self, gui_element_t *child) {
    self->children = realloc(self->children, sizeof(gui_element_t *) * (self->child_count + 1));
    self->children[self->child_count] = child;
    self->child_count++;
    child->parent = &self->base;
    child->scene = self->base.scene;
}



//======== GUI_SHAPE ========//
static void __gui_shape_calc_shape_bounds(gui_shape_t *self) {
    if (self->shape.precision == SHAPE_PRECISION_FLOAT32) {
        // shape is in percentage of container size
        gui_bounds_t *bounds = &self->elem->bounds;

        bounds2f_t pct_bounds = shape_get_boundsf(&self->shape);
        self->shape_get_bounds.size.width = bounds->inner.size.width * pct_bounds.size.x;
        self->shape_get_bounds.size.height = bounds->inner.size.height * pct_bounds.size.y;

        self->shape_get_bounds.pos.x = bounds->inner.pos.x + (bounds->inner.size.width * pct_bounds.pos.x);
        self->shape_get_bounds.pos.y = bounds->inner.pos.y + (bounds->inner.size.height * pct_bounds.pos.y);
    } else {
        // shape is absolute size
        self->shape_get_bounds = shape_get_bounds(&self->shape);
    }
}

static size2_t __gui_shape_measure_content(gui_element_t *elem) {
    gui_shape_t *self = (gui_shape_t *)((gui_container_t *)elem->impl)->impl;
    
    gui_style_display_t display_mode = __gui_element_get_display_mode(elem);
    gui_shape_scaling_t scaling = self->scaling_mode;

    if (scaling == GUI_SHAPE_SCALE_AUTO) {
        // if no children, scale to shape
        scaling = self->base.child_count > 0 ? GUI_SHAPE_SCALE_SHAPE : GUI_SHAPE_SCALE_ELEMENT;
    }

    // TODO: do we need to call this every time? only if parent bounds change or only if size is not absolute?
    __gui_shape_calc_shape_bounds(self);

    // we take the the size of the shape and content, and return a size that is the max of the two
    size2_t size = self->shape_get_bounds.size;

    if (self->base.child_count > 0) {
        size2_t content_size = __gui_container_measure_content(elem);

        if (scaling == GUI_SHAPE_SCALE_SHAPE || scaling == GUI_SHAPE_SCALE_AUTO) {
            if (content_size.width > size.width) {
                size.width = content_size.width;
            }
            if (content_size.height > size.height) {
                size.height = content_size.height;
            }
        } else if (scaling == GUI_SHAPE_SCALE_SHAPE) {
            // scale the shape down to the container size
            if (content_size.width > size.width) {
                size.width = content_size.width;
            }
            if (content_size.height > size.height) {
                size.height = content_size.height;
            }
        } else if (scaling == GUI_SHAPE_SCALE_ELEMENT) {
            size = content_size;
        }
    } else {
        if (scaling == GUI_SHAPE_SCALE_SHAPE || scaling == GUI_SHAPE_SCALE_AUTO) {
            size = self->shape_get_bounds.size;
        } else {
            size = SIZE2_ZERO;
        }
    }
    
    // if (self->base.child_count == 0 && display_mode == GUI_STYLE_DISPLAY_INLINE) {
    //     return self->shape_get_bounds.size;
    // } else {
    //     return __gui_container_measure_content(elem);
    // }

    return size;
}

static void __gui_shape_calc_layout_size(gui_element_t *elem, gui_element_t *prev_sibling, gui_element_t *next_sibling) {
    gui_shape_t *self = (gui_shape_t *)((gui_container_t *)elem->impl)->impl;

    gui_style_display_t display_mode = __gui_element_get_display_mode(elem);
    gui_shape_scaling_t scaling = self->scaling_mode;

    if (display_mode == GUI_STYLE_DISPLAY_NONE) {
        // don't calculate hidden elements
        return;
    }

    // if (self->base.child_count == 0 && 
    //     (display_mode == GUI_STYLE_DISPLAY_INLINE || 
    //     display_mode == GUI_STYLE_DISPLAY_INLINE_BLOCK)) {
    if (self->base.child_count == 0) {
        __gui_element_calc_layout_size(elem, prev_sibling, next_sibling);

        if (self->scaling_mode == GUI_SHAPE_SCALE_AUTO) {
            scaling = GUI_SHAPE_SCALE_SHAPE;
        }
    } else {
        __gui_container_calc_layout_size(elem, prev_sibling, next_sibling);

        if (self->scaling_mode == GUI_SHAPE_SCALE_AUTO) {
            scaling = GUI_SHAPE_SCALE_ELEMENT;
        }
        // if (!size2_eq(self->shape_get_bounds.size, elem->bounds.content.size)) {
        //     shape_resize(&self->shape, elem->bounds.content.size);
        // }
    }

    if (scaling == GUI_SHAPE_SCALE_SHAPE) {
        // scale the shape to the container size
        shape_resize(&self->shape, elem->bounds.content.size);
        self->shape_get_bounds.size = elem->bounds.content.size;
    } else if (scaling == GUI_SHAPE_SCALE_ELEMENT) {
        // scale the container to the shape size
        elem->bounds.content.size = self->shape_get_bounds.size;
    }

    

    if (!size2_eq(self->shape_get_bounds.size, elem->bounds.content.size)) {
        shape_resize(&self->shape, elem->bounds.content.size);
        self->shape_get_bounds.size = elem->bounds.content.size;
    }

    // if (!pt2_eq(self->shape_get_bounds.pos, elem->bounds.content.pos)) {
        shape_offset(&self->shape, (pt2_t){
            .x = elem->bounds.content.pos.x - self->shape_get_bounds.pos.x,
            .y = elem->bounds.content.pos.y - self->shape_get_bounds.pos.y,
        });
        // self->shape_get_bounds.pos = elem->bounds.content.pos;
    // }
}

static void __gui_shape_calc_layout_pos(gui_element_t *elem, gui_element_t *prev_sibling, gui_element_t *next_sibling) {
    __gui_container_calc_layout_pos(elem, prev_sibling, next_sibling);
}

static void __gui_shape_update(gui_element_t *elem) {
    __gui_container_update(elem);

    // gui_shape_t *self = (gui_shape_t *)((gui_container_t *)elem->impl)->impl;
}

static void __gui_shape_draw(gui_element_t *elem) {
    gui_shape_t *self = (gui_shape_t *)((gui_container_t *)elem->impl)->impl;

    if (self->shape.data == NULL) {
        error(CODE_NULL_REF, "__gui_shape_draw: shape.data is NULL");
        return;
    }

    canvas_t *canvas = elem->scene->base.base.engine->canvas;
    if (canvas == NULL) {
        error(CODE_NULL_REF, "__gui_shape_draw: canvas is NULL");
        return;
    }

    if (elem->style.bg_color.has_value) {
        canvas_fill_shape(canvas, self->shape.type, self->shape.data, elem->style.bg_color.value);
    }
    if (elem->style.border.style != LINE_STYLE_NONE) {
        // TODO: is it possible to draw all border parameters for various shapes??
        // i.e. tblr, placement, style...
        canvas_draw_shape(canvas, self->shape.type, self->shape.data, elem->style.border.color, 1);
    }

    // don't call base container draw as it will blow away the shape drawing
    __gui_container_draw_children(&self->base);

    elem->is_valid = true;
}

void gui_shape_init(gui_shape_t *self, shape_params_t *params) {
    if (params == NULL) {
        params = &SHAPE_PARAMS();
    }

    self->elem = &self->base.base;
    params->base.base.element_type = ELEMENT_TYPE_SHAPE;
    params->base.impl = self; // set container as base impl
    params->base.base.draw = params->base.base.draw ? params->base.base.draw : __gui_shape_draw;
    params->base.base.update = params->base.base.update ? params->base.base.update : __gui_shape_update;
    params->base.base.measure_content = params->base.base.measure_content ? params->base.base.measure_content : __gui_shape_measure_content;
    params->base.base.calc_layout_size = params->base.base.calc_layout_size ? params->base.base.calc_layout_size : __gui_shape_calc_layout_size;
    params->base.base.calc_layout_pos = params->base.base.calc_layout_pos ? params->base.base.calc_layout_pos : __gui_shape_calc_layout_pos;

    // params->base.base.style.bounds = bounds;

    // TODO: should this be forced to the shape size? or allow larger?
    // if (params->base.base.bounds.size.width < bounds.size.width) {
    //     params->base.base.bounds.size.width = bounds.size.width;
    // }
    // if (params->base.base.bounds.size.height < bounds.size.height) {
    //     params->base.base.bounds.size.height = bounds.size.height;
    // }

    gui_container_init(&self->base, &params->base);

    shape_copy(&self->shape, &params->shape);
    __gui_shape_calc_shape_bounds(self);
}





//======== GUI_LABEL ========//
code_t gui_label_set_text(gui_label_t *self, const char *text) {
    size_t str_len = strlcpy(self->text_buf, text, GUI_LABEL_TEXT_MAX);
    if (str_len < strnlen(text, GUI_LABEL_TEXT_MAX)) {
        return error(CODE_OVERFLOW, "label text buffer overflow");
    }
    __gui_element_invalidate(self->elem);
    return CODE_SUCCESS;
}

static void __gui_label_text_prop_changed(event_args_t *eargs) {
    gui_element_t *elem = (gui_element_t *)eargs->state;
    prop_t *prop = (prop_t *)eargs->sender;
    gui_label_t *self = (gui_label_t *)elem->impl;

    gui_label_set_text(self, prop_get_value(prop));

    self->text_bounds.size = self->font->measure_text(self->font, self->elem->scene->base.base.engine->canvas->surface, 
        self->elem->bounds.inner.pos.x, self->elem->bounds.inner.pos.y, self->text_buf, self->font_size, 0);
    
    __gui_element_prop_changed(eargs);
}

static size2_t __gui_label_measure_content(gui_element_t *elem) {
    gui_label_t *self = (gui_label_t *)elem->impl;

    return self->text_bounds.size;
}

static void __gui_label_calc_dimensions(gui_element_t *elem) {
    __gui_element_calc_dimensions(elem);
    elem->spacing.outer = spacing_add(elem->spacing.outer, spacing_uniform(1));
}

static void __gui_label_update(gui_element_t *elem) {
    __gui_element_update(elem);

    gui_label_t *self = (gui_label_t *)elem->impl;

    // TODO: font_measure_text
    // TODO: take into account text_wrap
    // self->text_bounds.size.width = self->base.bounds_abs.size.width * self->font_size;
    // self->text_bounds.size.height = self->base.bounds_abs.size.height * self->font_size;
    // self->text_bounds.pos.x = self->base.bounds.inner.pos.x + (self->base.bounds_abs.size.width - self->text_bounds.size.width) / 2;
}

static void __gui_label_draw(gui_element_t *elem) {
    __gui_element_draw(elem);

    gui_label_t *self = (gui_label_t *)elem->impl;
    canvas_t *canvas = elem->scene->base.base.engine->canvas;
    if (canvas == NULL) {
        error(CODE_NULL_REF, "__gui_label_draw: canvas is NULL");
        return;
    }

    // TODO: if we set this in update, any shared buffer between labels will be overwritten
    // the safest way would be to set it here immediately before drawing it
    // if (self->text_prop != NULL) {
    //     self->text = self->text_prop->get_value(self->text_prop);
    // }

    char *text;
    if (self->text_prop != NULL) {
        text = prop_to_str(self->text_prop);
    } else {
        text = self->text_buf;
    }

    canvas_draw_text(canvas, elem->bounds.inner.pos.x, elem->bounds.inner.pos.y, text, 
        self->text_color, elem->style.bg_color.has_value ? &elem->style.bg_color.value : NULL, 
        self->font, self->font_size, &self->text_bounds.size);

    // TODO: text auto-size vs. fixed size
    // if (size2_is_zero(elem->bounds_rel.size)) {
    //     // if rel_size is not set, auto-calc abs size based on text measurement
    //     elem->bounds_abs.size = elem->bounds_rel.size;
    // } // else rel_size is the size we force the text within
}

void gui_label_init(gui_label_t *self, label_params_t *params) {
    if (params == NULL) {
        params = &LABEL_PARAMS();
    }

    self->elem = &self->base;
    params->base.element_type = ELEMENT_TYPE_LABEL;
    params->base.impl = self;
    params->base.draw = params->base.draw ? params->base.draw : __gui_label_draw;
    params->base.update = params->base.update ? params->base.update : __gui_label_update;
    params->base.measure_content = params->base.measure_content ? params->base.measure_content : __gui_label_measure_content;
    params->base.calc_dimensions = params->base.calc_dimensions ? params->base.calc_dimensions : __gui_label_calc_dimensions;
    
    gui_element_init(&self->base, &params->base);
    self->text_prop = params->text_prop;
    mem->set(self->text_buf, 0, GUI_LABEL_TEXT_MAX);

    if (params->text_prop) {
        if (params->text) {
            warn("label text and text_prop are both set, text_prop will override text");
        }
        gui_label_set_text(self, params->text_prop->get_value(params->text_prop));
    } else if (params->text) {
        gui_label_set_text(self, params->text);
    }

    self->font = params->font;
    if (self->font == NULL) {
        self->font = font_get_default();
    }
    self->font_size = 1;
    self->text_color = params->text_color;

    // TODO: how to know the text size before layout has been called for the first time?
    // self->text_bounds.size = self->font->measure_text(self->font, 
    //     self->elem->scene->canvas->surface, 0, 0, self->text_buf, self->font_size);

    __gui_element_add_prop(&self->base, self->text_prop, __gui_label_text_prop_changed);
}





//======== GUI_SCENE ========//
static size2_t __gui_root_measure_content(gui_element_t *elem) {
    return elem->scene->base.base.bounds.size;
}

// static void __gui_root_calc_layout_size(gui_element_t *elem, gui_element_t *prev_sibling, gui_element_t *next_sibling) {
// }

// static void __gui_root_calc_layout_pos(gui_element_t *self, gui_element_t *prev_sibling, gui_element_t *next_sibling) {
// }


// void gui_scene_update(gui_scene_retained_t *self) {
//     self->root.elem->update(self->root.elem);
//     self->root.elem->calc_layout_size(self->root.elem, NULL, NULL);
//     self->root.elem->calc_layout_pos(self->root.elem, NULL, NULL);
// }

// void gui_scene_draw(gui_scene_retained_t *self) {
//     self->root.elem->draw(self->root.elem);
//     self->is_valid = true;
// }

static code_t __gui_scene_enter(gui_scene_t *scene) {
    gui_scene_retained_t *parent = (gui_scene_retained_t *)scene->impl;
    gui_scene_elements_t *self = (gui_scene_elements_t *)parent->impl;
    // resize root container to the size of the drawing surface
    nullable16_set(&self->root.elem->style.width, rect2_width(&parent->base.engine->canvas->surface->rect));
    nullable16_set(&self->root.elem->style.height, rect2_height(&parent->base.engine->canvas->surface->rect));
    nullable32_set(&self->root.elem->style.bg_color, parent->base.engine->canvas->clear_color);
    return CODE_SUCCESS;
}

static code_t __gui_scene_exit(gui_scene_t *scene) {
    gui_scene_retained_t *parent = (gui_scene_retained_t *)scene->impl;
    gui_scene_elements_t *self = (gui_scene_elements_t *)parent->impl;
    return CODE_UNHANDLED;
}

static code_t __gui_scene_update(gui_scene_t *scene) {
    gui_scene_retained_t *parent = (gui_scene_retained_t *)scene->impl;
    gui_scene_elements_t *self = (gui_scene_elements_t *)parent->impl;
    self->root.elem->update(self->root.elem);
    self->root.elem->calc_layout_size(self->root.elem, NULL, NULL);
    self->root.elem->calc_layout_pos(self->root.elem, NULL, NULL);
    return CODE_SUCCESS;
}

static code_t __gui_scene_draw(gui_scene_t *scene) {
    gui_scene_retained_t *parent = (gui_scene_retained_t *)scene->impl;
    gui_scene_elements_t *self = (gui_scene_elements_t *)parent->impl;
    self->root.elem->draw(self->root.elem);
    parent->is_valid = true;
    return CODE_SUCCESS;
}

static code_t __gui_scene_dispose(gui_scene_t *scene) {
    gui_scene_retained_t *self = (gui_scene_retained_t *)scene->impl;
    return CODE_UNHANDLED;
}

static void __gui_interface_elements_dispose(gui_interface_t *iface) {
    gui_interface_elements_t *self = (gui_interface_elements_t *)iface->impl;
    // Dispose of any resources specific to the elements interface here
}

code_t gui_interface_elements_init(gui_interface_elements_t *self) {
    try_fail(gui_interface_retained_init(&self->base, GUI_IMPL_ELEMENTS));
    self->base.impl = self;
    self->base.base.dispose = __gui_interface_elements_dispose;
    return CODE_SUCCESS;
}

code_t gui_scene_elements_init(gui_scene_elements_t *self, char *name, gui_theme_t *theme) {
    validate_not_null(self);
    
    gui_scene_config_t base_config = GUI_SCENE_CONFIG();
    base_config.gui_type = GUI_IMPL_ELEMENTS;
    base_config.theme = theme;
    base_config.on_scene_enter = __gui_scene_enter;
    base_config.on_scene_exit = __gui_scene_exit;
    base_config.on_scene_update = __gui_scene_update;
    base_config.on_scene_draw = __gui_scene_draw;
    base_config.on_scene_dispose = __gui_scene_dispose;

    try_fail(gui_scene_retained_init(&self->base, &gui_interface_elements_inst.base, name, &base_config));
    self->base.impl = self;
    self->active_element = NULL;

    container_params_t params = CONTAINER_PARAMS(.base.scene = self, .base.name = "scene_root");
    // nullable16_set(&params.base.style.width, rect2_width(&canvas->surface->rect));
    // nullable16_set(&params.base.style.height, rect2_height(&canvas->surface->rect));
    // params.base.style.bounds.size.width = rect2_width(&canvas->surface->rect);
    // params.base.style.bounds.size.height = rect2_height(&canvas->surface->rect);
    // nullable32_set(&params.base.style.bg_color, canvas->clear_color);
    params.base.measure_content = __gui_root_measure_content;
    // params.impl = &self->root;
    params.base.parent = NULL;
    params.base.scene = self;
    
    self->root.elem = &self->root.base.base;
    gui_container_init(&self->root.base, &params);

    return CODE_SUCCESS;
}

void gui_scene_add_element(gui_scene_elements_t *self, gui_element_t *elem) {
    if (elem->on_scene_changed != NULL) {
        elem->on_scene_changed(elem, self);
    } else {
        elem->scene = self;
    }
    gui_container_add_child(&self->root.base, elem);
}

static void __init_gui_elements(void *args) {
    gui_interface_elements_init(&gui_interface_elements_inst); 
    idgen_init(&__element_idgen, 1); 
    for (len_t i = 0; i < ELEMENT_TYPE_COUNT; i++) { 
        __element_type_counts[i] = 0; 
    } 
}

STARTUP_TASK(__init_gui_elements, SET_PRIORITY(PRIORITY_DEFAULT, 2), NULL);


#endif
#endif