// #include "t3/gui/elements/slider.h"
// #include "t3/gui/color.h"
// #include "t3/math2df.h"


// #if GUI_MODE_DEFAULT == GUI_MODE_RETAINED
// #if OS_CAPS(GUI_ELEMENTS_SLIDER)

// #define SLIDER_WIDTH 50
// #define SLIDER_TRACK_WIDTH 10
// #define SLIDER_KNOB_WIDTH 40
// #define SLIDER_KNOB_HEIGHT 30
// #define SLIDER_LABEL_HEIGHT 10
// #define SLIDER_LABEL_PAD 2

// static char __value_label_buf[8];
// round_rect2_t knob_rect = {
//     .r = 3,
//     .rect = {
//         .tl = {0, 0},
//         .br = {40, 40}
//     }
// };
// rect2_t track_rect = {
//     .tl = {0, 0},
//     .br = {.y = 150, .x = 10}
// };

// static void __gui_slider_draw_horizontal(gui_slider_t *self, gui_element_t *elem, bounds2_t *bounds, canvas_t *canvas, gui_color_theme_t *theme) {
//     error(CODE_UNIMPLEMENTED, "__gui_slider_draw_horizontal: unimplemented");
// }

// static void __gui_slider_draw_vertical(gui_slider_t *self, gui_element_t *elem, bounds2_t *bounds, canvas_t *canvas, gui_color_theme_t *theme) {
//     bounds2_t b = *bounds;
    
//     float value;
//     if (self->is_inverted) {
//         value = vector1_lerp(self->range.y, self->range.x, self->value);
//     } else {
//         value = vector1_lerp(self->range.x, self->range.y, self->value);
//     }
    
//     // VALUE LABEL
//     int text_len = vector1_range_format(value, self->range.x, self->range.y, self->value_format, __value_label_buf, sizeof(__value_label_buf) / 2);
//     if (text_len >= sizeof(__value_label_buf)) {
//         error(CODE_OVERFLOW, "__gui_slider_draw_vertical: value label buffer overflow");
//         __value_label_buf[sizeof(__value_label_buf) - 1] = '\0';
//     }
//     size2_t value_lbl_size = theme->sliders.VALUE_TEXT_FONT->measure_text(theme->sliders.VALUE_TEXT_FONT, 
//         canvas->surface, b.pos.x, b.pos.y, __value_label_buf, 2, 0);

//     b.pos.y = bounds->pos.y + SLIDER_LABEL_PAD;
//     b.pos.x = (bounds->pos.x + (bounds->size.width / 2)) - (value_lbl_size.width / 2);
//     canvas_draw_text(canvas, b.pos.x, b.pos.y, __value_label_buf, 
//         theme->sliders.VALUE_TEXT_COLOR, NULL, theme->sliders.VALUE_TEXT_FONT, 2, &value_lbl_size);
    
//     // NAME LABEL
//     char *name_txt = self->label_text != NULL ? self->label_text : self->base.debug_name;
//     b.size.width = bounds->size.width - (SLIDER_LABEL_PAD * 2);
//     b.size.height = SLIDER_LABEL_HEIGHT;
//     size2_t name_lbl_size = theme->sliders.LABEL_TEXT_FONT->measure_text(theme->sliders.LABEL_TEXT_FONT, 
//         canvas->surface, 0, 0, name_txt, 1, 0);
//     b.pos.x = (bounds->pos.x + (bounds->size.width / 2)) - (name_lbl_size.width / 2);
//     if (b.pos.x < 0) {
//         // TODO: measure text with either word wrap or truncate
//         b.pos.x = 0;
//     }
//     b.pos.y = (bounds->pos.y + bounds->size.height) - (name_lbl_size.height + SLIDER_LABEL_PAD);
//     canvas_draw_text(canvas, b.pos.x, b.pos.y, name_txt, 
//         theme->sliders.LABEL_TEXT_COLOR, NULL, theme->sliders.LABEL_TEXT_FONT, 1, &name_lbl_size);

//     // TRACK
//     b.pos.x = bounds->pos.x + 20;
//     b.pos.y = bounds->pos.y + value_lbl_size.height + SLIDER_LABEL_PAD;
//     b.size.width = SLIDER_TRACK_WIDTH;
//     b.size.height = bounds->size.height - (value_lbl_size.height + name_lbl_size.height + (SLIDER_LABEL_PAD * 2));
//     canvas_fill_rect(canvas, b.pos.x, b.pos.y, b.size.width, b.size.height, 
//         elem->style.bg_color.has_value ? elem->style.bg_color.value : theme->sliders.TRACK_BG_COLOR);

//     // KNOB
//     float knob_y = (b.pos.y + (b.size.height - SLIDER_KNOB_HEIGHT)) - (value * (b.size.height - SLIDER_KNOB_HEIGHT));
    
//     b.pos.x = bounds->pos.x + 5;
//     b.pos.y = knob_y;
//     b.size.width = SLIDER_KNOB_WIDTH;
//     b.size.height = SLIDER_KNOB_HEIGHT;
//     canvas_fill_round_rect(canvas, b.pos.x, b.pos.y, 
//         b.size.width, b.size.height, 3, elem->style.bg_color.has_value ? elem->style.bg_color.value : theme->sliders.KNOB_BG_COLOR);
//     // KNOB LINES
//     canvas_draw_hline(canvas, b.pos.x + 5, b.pos.y + 10, b.size.width - 10, theme->sliders.KNOB_LINES_COLOR, 1);
//     canvas_draw_hline(canvas, b.pos.x + 5, b.pos.y + 15, b.size.width - 10, theme->sliders.KNOB_LINES_COLOR, 1);
//     canvas_draw_hline(canvas, b.pos.x + 5, b.pos.y + 20, b.size.width - 10, theme->sliders.KNOB_LINES_COLOR, 1);

//     canvas_draw_vline(canvas, bounds->pos.x + bounds->size.width, bounds->pos.y, 
//         bounds->size.height, theme->sliders.BORDER_COLOR, 1);
// }

// static void __gui_slider_draw(gui_element_t *elem) {
//     gui_slider_t *self = elem->impl;

//     if (elem->scene == NULL) {
//         error(CODE_NULL_REF, "__gui_slider_draw: elem->scene is NULL");
//         return;
//     }
//     if (elem->scene->base.base.engine->canvas == NULL) {
//         error(CODE_NULL_REF, "__gui_slider_draw: canvas is NULL");
//         return;
//     }

//     if (self->is_vertical) {
//         __gui_slider_draw_vertical(self, elem, &elem->bounds.inner, elem->scene->base.base.engine->canvas, elem->scene->base.base.theme);
//     } else {
//         __gui_slider_draw_horizontal(self, elem, &elem->bounds.inner, elem->scene->base.base.engine->canvas, elem->scene->base.base.theme);
//     }
// }

// void __gui_slider_apply_theme(gui_element_t *elem, gui_color_theme_t *theme) {
//     gui_slider_t *self = elem->impl;
//     if (theme == NULL) {
//         error(CODE_NULL_REF, "__gui_slider_apply_theme: theme is NULL");
//         return;
//     }

//     // nullable_color_set(&elem->style.bg_color, theme->sliders.BG);
//     // nullable_color_set(&elem->style.border.color, theme->sliders.BORDER);
//     // nullable_color_set(&self->knob.base.base.style.bg_color, theme->sliders.KNOB_BG);
//     // nullable_color_set(&self->knob.base.base.style.border.color, theme->sliders.KNOB_BORDER);
//     // nullable_color_set(&self->track.base.base.style.bg_color, theme->sliders.TRACK_BG);
//     // nullable_color_set(&self->track.base.base.style.border.color, theme->sliders.TRACK_BORDER);
// }

// static void __gui_slider_update(gui_element_t *elem) {
//     gui_slider_t *self = elem->impl;

//     if (self->value < self->range.x) {
//         self->value = self->range.x;
//     } else if (self->value > self->range.y) {
//         self->value = self->range.y;
//     }
// }

// static void __gui_slider_value_prop_changed(event_args_t *eargs) {
//     gui_slider_t *self = eargs->state;
//     self->value = *(float *)self->value_prop->pvalue;
// }

// code_t gui_slider_init(gui_slider_t *self, slider_params_t *config) {
//     if (config == NULL) {
//         config = &SLIDER_PARAMS();
//     }
    
//     self->is_vertical = config->is_vertical;
//     self->value = config->value;
//     self->range = config->range;
//     self->step = config->step;
//     self->is_inverted = config->is_inverted;
//     self->value_format = config->value_format;
//     self->value_prop = config->value_prop;
//     self->label_text = config->label_text;

//     if (self->value_prop != NULL) {
//         if (self->value_prop->datatype != DATATYPE_FLOAT32) {
//             error(CODE_INVALID_TYPE, "gui_slider_init: value_prop must be of type DATATYPE_FLOAT32");
//             return CODE_INVALID_TYPE;
//         }
//         if (self->value_prop->pvalue == NULL) {
//             self->value_prop->pvalue = &self->value;
//         } else {
//             event_subscribe(&self->value_prop->value_changed, __gui_slider_value_prop_changed, self);
//         }
//     }

//     // BASE CONTAINER
//     self->elem = &self->base;
//     config->base.element_type = ELEMENT_TYPE_SLIDER;
//     nullable16_set(&config->base.style.width, SLIDER_WIDTH);
//     nullable16_set(&config->base.style.height, 170); // full height/width of the parent element...
//     config->base.impl = self;
//     config->base.draw = __gui_slider_draw;
//     config->base.update = __gui_slider_update;
//     // nullable_color_set(&config->base.base.style.bg_color, config->theme.BG);
//     // gui_container_init(&self->base, &config->base);
//     gui_element_init(&self->base, &config->base);

//     // config->label.base.name = "label";
//     // if (config->label.text == NULL && config->label.text == NULL) {
//     //     config->label.text = "slider";
//     // }
//     // config->label.font_size = 2;
//     // config->label.base.style.position = GUI_STYLE_POSITION_RELATIVE;
//     // nullable16_set(&config->label.base.style.top, 170 - 20);
//     // config->base.style.margin = spacing_uniform(2);
//     // gui_label_init(&self->label, &config->label);


//     // // KNOB SHAPE
//     // config->knob.base.base.name = "knob";
//     // config->knob.shape.type = SHAPE_ROUND_RECT;
//     // config->knob.shape.data = &knob_rect;
//     // config->knob.base.base.style.position = GUI_STYLE_POSITION_RELATIVE;
//     // config->knob.base.base.style.display = GUI_STYLE_DISPLAY_INLINE_BLOCK;
//     // nullable16_set(&config->knob.base.base.style.top, 0);
//     // nullable16_set(&config->knob.base.base.style.left, 5);
//     // nullable_color_set(&config->knob.base.base.style.bg_color, config->theme.KNOB_BG);
//     // config->knob.base.base.style.border = (gui_border_t){
//     //     .color = config->theme.KNOB_BORDER,
//     //     .placement = BORDER_PLACEMENT_INNER,
//     //     .style = BORDER_STYLE_SOLID,
//     //     .size = spacing_uniform(1)
//     // };
    
//     // // TRACK SHAPE
//     // config->track.base.base.name = "track";
//     // config->track.shape.type = SHAPE_RECT;
//     // config->track.shape.data = &track_rect;
//     // config->track.base.base.style.position = GUI_STYLE_POSITION_RELATIVE;
//     // config->track.base.base.style.display = GUI_STYLE_DISPLAY_INLINE_BLOCK;
//     // nullable16_set(&config->track.base.base.style.top, 0);
//     // nullable16_set(&config->track.base.base.style.left, 20);
//     // nullable_color_set(&config->track.base.base.style.bg_color, config->theme.TRACK_BG);
//     // config->track.base.base.style.border = (gui_border_t){
//     //     .color = config->theme.TRACK_BORDER,
//     //     .placement = BORDER_PLACEMENT_INNER,
//     //     .style = BORDER_STYLE_SOLID,
//     //     .size = spacing_uniform(1)
//     // };

//     // gui_element_init(self->elem, &config->base.base);

//     // gui_shape_init(&self->knob, &config->knob);
//     // gui_shape_init(&self->track, &config->track);
//     // gui_shape_init(&slider->fill, &config->fill);
//     // gui_label_init(&slider->label, &config->label);

    

//     // gui_container_add_child(&self->base, self->track.elem);
//     // gui_container_add_child(&self->base, self->knob.elem);
//     // gui_container_add_child(&self->base, self->label.elem);
// }


// #endif
// #endif