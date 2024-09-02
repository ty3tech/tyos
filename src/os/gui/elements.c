#include "t3/gui/elements.h"
#include "t3/gui/fonts/ascii.h"
#include "t3/shared/hash.h"


idgen_t __element_idgen;
// idgen_t __element_type_idgen[ELEMENT_TYPE_COUNT];
len_t __element_type_counts[ELEMENT_TYPE_COUNT];
// static hashtable_t __element_ids;


const gui_params_t gui_params_def = {
    .element_type = ELEMENT_TYPE_BASE,
    .bounds = {
        .pos = {0, 0},
        .size = {0, 0},
    },
    .name = NULL,
    .parent = NULL,
    .scene = NULL,
    .draw = NULL,
    .update = NULL,
    .dispose = NULL,
    .is_visible = true,
    .bg_color = NULL,
    .border = NULL,
};

const label_params_t label_params_def = {
    .base = gui_params_def,
    .font = &ascii_font,
    .font_size = 1,
    .text_wrap = TEXT_WRAP_NONE,
    .text_color = {
        .color32 = 0xffffffff,
    }
};

const container_params_t container_params_def = {
    .base = gui_params_def,
    .impl = NULL,
};

const shape_params_t shape_params_def = {
    .base = container_params_def,
    .shape = {
        .type = SHAPE_RECT,
        .data = NULL
    },
};


static id32_t __get_element_id(element_type_t type) {
    return idgen_next(&__element_idgen);
}

static const char *__get_element_type_name(element_type_t type) {
    switch (type) {
        case ELEMENT_TYPE_BASE:
            return "base";
        case ELEMENT_TYPE_CONTAINER:
            return "container";
        case ELEMENT_TYPE_SHAPE:
            return "shape";
        case ELEMENT_TYPE_LABEL:
            return "label";
        default:
            return "unknown";
    }
}


//======== GUI_BORDER ========//
gui_border_t gui_border_uniform(dim_t size, color_t color, border_placement_t placement, border_style_t style) {
    return (gui_border_t) {
        .size = spacing_uniform(size),
        .color = color,
        .placement = placement,
        .style = style,
    };
}



//======== GUI_ELEMENT ========//
static void __gui_element_invalidate(gui_element_t *self) {
    self->is_valid = false;
    self->scene->is_valid = false;
}

static void *__gui_element_prop_changed(event_t *event, void *sender, void *args, void *state) {
    __gui_element_invalidate((gui_element_t *)state);
}

static void __gui_element_add_prop(gui_element_t *self, prop_t *prop) {
    if (prop != NULL) {
        event_subscribe(&prop->value_changed, __gui_element_prop_changed, self);
    }
}

static void __gui_element_update(gui_element_t *self) {
    // Update the absolute position of the label based on the parent's position
    if (self->parent != NULL) {
        self->bounds_abs.pos.x = self->bounds_rel.pos.x + self->parent->bounds_abs.pos.x;
        self->bounds_abs.pos.y = self->bounds_rel.pos.y + self->parent->bounds_abs.pos.y;
    }
}

static void __gui_element_draw(gui_element_t *self) {
    if (self->bg_color != NULL) {
        canvas_fill_bounds(self->scene->canvas, &self->bounds_abs, *self->bg_color);
    }

    if (self->border != NULL) {
        canvas_draw_border(self->scene->canvas, &self->bounds_abs, &self->border->size, 
            self->border->placement, self->border->style, self->border->color);
    }

    self->is_valid = true;
}

void gui_element_init(gui_element_t *self, gui_params_t *params) {
    if (params == NULL) {
        params = (gui_params_t*)&gui_params_def;
    }

    self->id = __get_element_id(params->element_type);
    self->element_type = params->element_type;
    __element_type_counts[params->element_type]++;
    
    self->bounds_rel = params->bounds;
    self->bounds_abs = self->bounds_rel;

    self->scene = params->scene;
    self->parent = params->parent;
    self->impl = params->impl;

    self->draw = params->draw ? params->draw : __gui_element_draw;
    self->update = params->update ? params->update : __gui_element_update;
    self->dispose = params->dispose;
    
    // TODO: alloc here or expect that this is stored on the outer scope?
    if (params->border) {
        self->border = malloc(sizeof(gui_border_t));
        *self->border = *params->border;
    } else {
        self->border = NULL;
    }
    self->bg_color = params->bg_color;
    self->is_visible = params->is_visible;

    if (params->name) {
        debug_name_set(self, params->name);
    } else {
        debug_name_setf(self, "%s_%u", __get_element_type_name(params->element_type), self->id);
    }
}




//======== GUI_CONTAINER ========//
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

void gui_container_init(gui_container_t *self, container_params_t *params) {
    if (params == NULL) {
        params = (container_params_t *)&container_params_def;
    }

    params->base.impl = self;
    if (params->impl == NULL) {
        params->base.element_type = ELEMENT_TYPE_CONTAINER;
    }
    params->base.update = params->base.update ? params->base.update : __gui_container_update;
    params->base.draw = params->base.draw ? params->base.draw : __gui_container_draw;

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
static void __gui_shape_update(gui_element_t *elem) {
    __gui_container_update(elem);

    gui_shape_t *self = (gui_shape_t *)((gui_container_t *)elem->impl)->impl;
}

static void __gui_shape_draw(gui_element_t *elem) {
    gui_shape_t *self = (gui_shape_t *)((gui_container_t *)elem->impl)->impl;

    if (self->shape.data == NULL) {
        return;
    }

    canvas_t *canvas = elem->scene->canvas;
    if (elem->bg_color != NULL) {
        canvas_fill_shape(canvas, self->shape.type, self->shape.data, *elem->bg_color);
    }
    if (elem->border != NULL) {
        // TODO: is it possible to draw all border parameters for various shapes??
        // i.e. tblr, placement, style...
        canvas_draw_shape(canvas, self->shape.type, self->shape.data, elem->border->color);
    }

    // don't call base container draw as it will blow away the shape drawing
    __gui_container_draw_children(&self->base);

    elem->is_valid = true;
}

void gui_shape_init(gui_shape_t *self, shape_params_t *params) {
    if (params == NULL) {
        params = (shape_params_t *)&shape_params_def;
    }

    params->base.base.element_type = ELEMENT_TYPE_SHAPE;
    params->base.impl = self; // set container as base impl
    params->base.base.draw = params->base.base.draw ? params->base.base.draw : __gui_shape_draw;
    params->base.base.update = params->base.base.update ? params->base.base.update : __gui_shape_update;

    bounds2_t bounds = shape_bounds(&params->shape);
    params->base.base.bounds = bounds;

    // TODO: should this be forced to the shape size? or allow larger?
    // if (params->base.base.bounds.size.width < bounds.size.width) {
    //     params->base.base.bounds.size.width = bounds.size.width;
    // }
    // if (params->base.base.bounds.size.height < bounds.size.height) {
    //     params->base.base.bounds.size.height = bounds.size.height;
    // }

    gui_container_init(&self->base, &params->base);
    self->shape = params->shape;
}





//======== GUI_LABEL ========//
static void __gui_label_update(gui_element_t *elem) {
    __gui_element_update(elem);

    gui_label_t *self = (gui_label_t *)elem->impl;

    // if (self->text_prop != NULL) {
    //     self->text = self->text_prop->get_value(self->text_prop);
    // }

    // TODO: font_measure_text
    // TODO: take into account text_wrap
    // self->text_bounds.size.width = self->base.bounds_abs.size.width * self->font_size;
    // self->text_bounds.size.height = self->base.bounds_abs.size.height * self->font_size;
    self->text_bounds.pos.x = self->base.bounds_abs.pos.x + (self->base.bounds_abs.size.width - self->text_bounds.size.width) / 2;
}

static void __gui_label_draw(gui_element_t *elem) {
    __gui_element_draw(elem);

    gui_label_t *self = (gui_label_t *)elem->impl;
    canvas_t *canvas = elem->scene->canvas;

    // TODO: if we set this in update, any shared buffer between labels will be overwritten
    // the safest way would be to set it here immediately before drawing it
    if (self->text_prop != NULL) {
        self->text = self->text_prop->get_value(self->text_prop);
    }

    canvas_draw_text(canvas, elem->bounds_abs.pos.x, elem->bounds_abs.pos.y, self->text, 
        self->text_color, elem->bg_color, self->font, self->font_size, &self->text_bounds.size);

    // TODO: auto-size vs. fixed size
    if (size2_is_zero(elem->bounds_rel.size)) {
        // if rel_size is not set, auto-calc abs size based on text measurement
        elem->bounds_abs.size = elem->bounds_rel.size;
    } // else rel_size is the size we force the text within
}

void gui_label_init(gui_label_t *self, label_params_t *params) {
    if (params == NULL) {
        params = (label_params_t *)&label_params_def;
    }

    params->base.element_type = ELEMENT_TYPE_LABEL;
    params->base.impl = self;
    params->base.draw = params->base.draw ? params->base.draw : __gui_label_draw;
    params->base.update = params->base.update ? params->base.update : __gui_label_update;
    
    gui_element_init(&self->base, &params->base);
    self->text_prop = params->text_prop;
    self->text = params->text;
    self->font = params->font;
    self->font_size = 1;
    self->text_color = params->text_color;

    __gui_element_add_prop(&self->base, self->text_prop);
}





//======== GUI_SCENE ========//
void gui_scene_init(gui_scene_t *self, canvas_t *canvas, stopwatch_t *clk) {
    self->canvas = canvas;
    self->clk = clk;
    self->active_element = NULL;

    container_params_t params = container_params_def;
    params.base.scene = self;
    params.base.name = "scene_root";
    params.base.bounds.size.width = rect_width(&canvas->surface->rect);
    params.base.bounds.size.height = rect_height(&canvas->surface->rect);
    params.base.bg_color = &canvas->clear_color;
    
    gui_container_init(&self->root, &params);
}

void gui_scene_update(gui_scene_t *self) {
    self->root.base.update(&self->root.base);
}

void gui_scene_draw(gui_scene_t *self) {
    self->root.base.draw(&self->root.base);
    self->is_valid = true;
}