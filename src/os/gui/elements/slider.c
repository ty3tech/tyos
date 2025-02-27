#include "t3/gui/elements/slider.h"
#include "t3/gui/color.h"


#if OS_CAPS(GUI_ELEMENTS_SLIDER)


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
        .tl = {0, 15},
        .br = {100, 25}
    };

    // BASE CONTAINER
    self->elem = &self->base.base;
    config->base.base.element_type = ELEMENT_TYPE_SLIDER;
    config->base.base.style.display = GUI_STYLE_DISPLAY_BLOCK;
    nullable16_set(&config->base.base.style.width, 50);
    nullable16_set(&config->base.base.style.height, 150);
    config->base.impl = self;
    config->base.base.style.bg_color = (nullable_color_t){ .has_value = true, .value = rgba(200, 0, 0, 255) };
    gui_container_init(&self->base, &config->base);

    // KNOB SHAPE
    config->knob.shape.type = SHAPE_ROUND_RECT;
    config->knob.shape.data = &knob_rect;
    config->knob.base.base.style.position = GUI_STYLE_POSITION_ABSOLUTE;
    config->knob.base.base.style.display = GUI_STYLE_DISPLAY_BLOCK;
    nullable32_set(&config->knob.base.base.style.bg_color, color32(0xaaaaaaaa).color32);
    config->knob.base.base.style.border = (gui_border_t){
        .color = color32(0xffffffff),
        .placement = BORDER_PLACEMENT_INNER,
        .style = BORDER_STYLE_SOLID,
        .size = spacing_uniform(1)
    };
    
    // TRACK SHAPE
    config->track.shape.type = SHAPE_RECT;
    config->track.shape.data = &track_rect;
    config->track.base.base.style.position = GUI_STYLE_POSITION_ABSOLUTE;
    config->track.base.base.style.display = GUI_STYLE_DISPLAY_BLOCK;
    nullable32_set(&config->knob.base.base.style.bg_color, color32(0x33333333).color32);
    config->track.base.base.style.border = (gui_border_t){
        .color = color32(0x66666666),
        .placement = BORDER_PLACEMENT_INNER,
        .style = BORDER_STYLE_SOLID,
        .size = spacing_uniform(1)
    };

    // gui_element_init(self->elem, &config->base.base);

    // gui_shape_init(&self->knob, &config->knob);
    // gui_shape_init(&self->track, &config->track);
    // gui_shape_init(&slider->fill, &config->fill);
    // gui_label_init(&slider->label, &config->label);

    

    // gui_container_add_child(&self->base, self->track.elem);
    // gui_container_add_child(&self->base, self->knob.elem);
}


#endif