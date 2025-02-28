#include "t3/gui/elements/slider.h"
#include "t3/gui/color.h"


#if OS_CAPS(GUI_ELEMENTS_SLIDER)

round_rect2_t knob_rect = {
    .r = 3,
    .rect = {
        .tl = {0, 0},
        .br = {40, 40}
    }
};
rect2_t track_rect = {
    .tl = {0, 0},
    .br = {.y = 150, .x = 10}
};

static void __gui_slider_draw(gui_element_t *elem) {
    gui_slider_t *self = elem->impl;

    if (elem->scene == NULL) {
        error(CODE_NULL_REF, "__gui_slider_draw: elem->scene is NULL");
        return;
    }
    canvas_t *canvas = elem->scene->canvas;
    if (canvas == NULL) {
        error(CODE_NULL_REF, "__gui_slider_draw: canvas is NULL");
        return;
    }

    canvas_fill_rect(canvas, elem->bounds.content.pos.x + 20, elem->bounds.content.pos.y, 
        rect_width(&track_rect), rect_height(&track_rect), elem->style.bg_color.has_value ? 
        elem->style.bg_color.value : elem->scene->theme->sliders.TRACK_BG);

    canvas_fill_round_rect(canvas, elem->bounds.content.pos.x + 5, elem->bounds.content.pos.y, 
        40, 40, 3, elem->style.bg_color.has_value ? elem->style.bg_color.value : elem->scene->theme->sliders.KNOB_BG);
}

void __gui_slider_apply_theme(gui_element_t *elem, gui_color_theme_t *theme) {
    gui_slider_t *self = elem->impl;
    if (theme == NULL) {
        error(CODE_NULL_REF, "__gui_slider_apply_theme: theme is NULL");
        return;
    }

    // nullable_color_set(&elem->style.bg_color, theme->sliders.BG);
    // nullable_color_set(&elem->style.border.color, theme->sliders.BORDER);
    // nullable_color_set(&self->knob.base.base.style.bg_color, theme->sliders.KNOB_BG);
    // nullable_color_set(&self->knob.base.base.style.border.color, theme->sliders.KNOB_BORDER);
    // nullable_color_set(&self->track.base.base.style.bg_color, theme->sliders.TRACK_BG);
    // nullable_color_set(&self->track.base.base.style.border.color, theme->sliders.TRACK_BORDER);
}

code_t gui_slider_init(gui_slider_t *self, slider_params_t *config) {
    if (config == NULL) {
        config = &SLIDER_PARAMS();
    }
    
    round_rect2_t knob_rect = {
        .r = 3,
        .rect = {
            .tl = {0, 0},
            .br = {40, 40}
        }
    };
    rect2_t track_rect = {
        .tl = {0, 0},
        .br = {150, 10}
    };

    // BASE CONTAINER
    self->elem = &self->base;
    config->base.element_type = ELEMENT_TYPE_SLIDER;
    config->base.style.display = GUI_STYLE_DISPLAY_BLOCK;
    nullable16_set(&config->base.style.width, 50);
    nullable16_set(&config->base.style.height, 150);
    config->base.impl = self;
    config->base.draw = __gui_slider_draw;
    // nullable_color_set(&config->base.base.style.bg_color, config->theme.BG);
    // gui_container_init(&self->base, &config->base);
    gui_element_init(&self->base, &config->base);


    // // KNOB SHAPE
    // config->knob.base.base.name = "knob";
    // config->knob.shape.type = SHAPE_ROUND_RECT;
    // config->knob.shape.data = &knob_rect;
    // config->knob.base.base.style.position = GUI_STYLE_POSITION_RELATIVE;
    // config->knob.base.base.style.display = GUI_STYLE_DISPLAY_INLINE_BLOCK;
    // nullable16_set(&config->knob.base.base.style.top, 0);
    // nullable16_set(&config->knob.base.base.style.left, 5);
    // nullable_color_set(&config->knob.base.base.style.bg_color, config->theme.KNOB_BG);
    // config->knob.base.base.style.border = (gui_border_t){
    //     .color = config->theme.KNOB_BORDER,
    //     .placement = BORDER_PLACEMENT_INNER,
    //     .style = BORDER_STYLE_SOLID,
    //     .size = spacing_uniform(1)
    // };
    
    // // TRACK SHAPE
    // config->track.base.base.name = "track";
    // config->track.shape.type = SHAPE_RECT;
    // config->track.shape.data = &track_rect;
    // config->track.base.base.style.position = GUI_STYLE_POSITION_RELATIVE;
    // config->track.base.base.style.display = GUI_STYLE_DISPLAY_INLINE_BLOCK;
    // nullable16_set(&config->track.base.base.style.top, 0);
    // nullable16_set(&config->track.base.base.style.left, 20);
    // nullable_color_set(&config->track.base.base.style.bg_color, config->theme.TRACK_BG);
    // config->track.base.base.style.border = (gui_border_t){
    //     .color = config->theme.TRACK_BORDER,
    //     .placement = BORDER_PLACEMENT_INNER,
    //     .style = BORDER_STYLE_SOLID,
    //     .size = spacing_uniform(1)
    // };

    // gui_element_init(self->elem, &config->base.base);

    // gui_shape_init(&self->knob, &config->knob);
    // gui_shape_init(&self->track, &config->track);
    // gui_shape_init(&slider->fill, &config->fill);
    // gui_label_init(&slider->label, &config->label);

    

    // gui_container_add_child(&self->base, self->track.elem);
    // gui_container_add_child(&self->base, self->knob.elem);
}


#endif