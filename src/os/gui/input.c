#include "t3/gui/input.h"



#if OS_CAPS(GUI_INPUT)

static void __gui_input_mgr_on_input_event(event_t *event, void *sender, void *args, void *state) {
    gui_input_mgr_t *self = (gui_input_mgr_t *)state;
    gui_input_t *input = (gui_input_t *)sender;
    gui_input_event_args_t *event_args = (gui_input_event_args_t *)args;
    
    if (self == NULL || input == NULL || event_args == NULL) {
        error(CODE_NULL_REF, "__gui_input_mgr_on_input_event: self, input, or event_args is NULL");
        return;
    }

    // if we're using an event queue, we have to assume these event_args are stack allocated
    // and need to be in the heap since by the time they're processed, the stack frame
    // will be gone along with the event_args. so, we create a copy here which is
    // not ideal, and could use a better solution, but for now this works
    // TODO: maybe a pool, but the arg size is variable
    // TODO: maybe just a pre-allocated chunk of memory that we self-manage for the queue?
    if (event_args->event_type == GUI_INPUT_EVENT_VERTICAL_SCROLL ||
        event_args->event_type == GUI_INPUT_EVENT_HORIZONTAL_SCROLL) {
        gui_input_scroll_event_args_t *scroll_args = (gui_input_scroll_event_args_t *)event_args;
        if (pt2_is_zero(scroll_args->delta)) {
            // no change, so don't bother
            return;
        }
        gui_input_scroll_event_args_t *event_args_copy = MALLOC(sizeof(gui_input_scroll_event_args_t));
        *event_args_copy = *scroll_args;
        event_args_copy->base.impl = event_args_copy;
        try(queue_enqueue(&self->event_queue, event_args_copy));
    } else if (event_args->event_type == GUI_INPUT_EVENT_PRESS ||
        event_args->event_type == GUI_INPUT_EVENT_RELEASE ||
        event_args->event_type == GUI_INPUT_EVENT_CLICK) {
        gui_input_button_event_args_t *button_args = (gui_input_button_event_args_t *)event_args;
        if (button_args->last_change == 0) {
            // no change, so don't bother
            return;
        }
        gui_input_button_event_args_t *event_args_copy = MALLOC(sizeof(gui_input_button_event_args_t));
        *event_args_copy = *button_args;
        event_args_copy->base.impl = event_args_copy;
        try(queue_enqueue(&self->event_queue, event_args_copy));
    } else if (event_args->event_type == GUI_INPUT_EVENT_MOVE ||
        event_args->event_type == GUI_INPUT_EVENT_HOVER) {
        gui_input_pointer_event_args_t *pointer_args = (gui_input_pointer_event_args_t *)event_args;
        if (pointer_args->pos.x == 0 && pointer_args->pos.y == 0) {
            // no change, so don't bother
            return;
        }
        gui_input_pointer_event_args_t *event_args_copy = MALLOC(sizeof(gui_input_pointer_event_args_t));
        *event_args_copy = *pointer_args;
        event_args_copy->base.impl = event_args_copy;
        try(queue_enqueue(&self->event_queue, event_args_copy));
    } else {
        error(CODE_INVALID_TYPE, "__gui_input_mgr_on_input_event: invalid event type %d", event_args->event_type);
        return;
    }
}

code_t gui_input_mgr_init(gui_input_mgr_t *self, gui_input_t **inputs, slen_t input_count) {
    validate(self != NULL);
    validate(inputs != NULL);
    validate(input_count > 0);

    self->inputs = MALLOC(sizeof(gui_input_t *) * input_count);
    if (self->inputs == NULL) {
        return error(CODE_ALLOC_FAIL, "gui_input_mgr_init: failed to allocate memory for inputs");
    }
    for (slen_t i = 0; i < input_count; i++) {
        self->inputs[i] = inputs[i];
        if (self->inputs[i] == NULL) {
            return error(CODE_NULL_REF, "gui_input_mgr_init: input is NULL");
        }
    }
    self->input_count = input_count;

    queue_config_t queue_cfg = QUEUE_CONFIG();
    debug_name_set(&queue_cfg, "gui_input_mgr_event_queue");
    queue_init(&self->event_queue, &queue_cfg);

    for (slen_t i = 0; i < input_count; i++) {
        gui_input_t *input = inputs[i];
        if (input == NULL) {
            error(CODE_NULL_REF, "gui_input_mgr_init: input is NULL");
            return CODE_NULL_REF;
        }
        event_subscribe(&input->on_input_event, __gui_input_mgr_on_input_event, self);
    }

    return CODE_SUCCESS;
}

code_t gui_input_mgr_update(gui_input_mgr_t *self) {
    validate(self != NULL);

    slen_t failures = 0;

    for (slen_t i = 0; i < self->input_count; i++) {
        gui_input_t *input = self->inputs[i];
        if (input == NULL) {
            error(CODE_NULL_REF, "gui_input_mgr_update: input is NULL");
            return CODE_NULL_REF;
        }
        if (input->impl_update != NULL) {
            if_not_try(input->impl_update(input, &self->event_queue)) {
                failures++;
            }
        }
    }

    if (failures > 0 && failures == self->input_count) {
        return error(CODE_ERROR, "gui_input_mgr_update: all inputs failed to update");
    } else if (failures > 0) {
        return error(CODE_PARTIAL_SUCCESS, "gui_input_mgr_update: %u inputs failed to update", failures);
    } else {
        return CODE_SUCCESS;
    }
}

// TODO: implement? ideally we would not need to add/remove inputs at runtime other than on init,
// but this is here for flexibility
code_t gui_input_mgr_add(gui_input_mgr_t *self, gui_input_t *input);

code_t gui_input_mgr_remove(gui_input_mgr_t *self, gui_input_t *input);

void gui_input_mgr_dispose(gui_input_mgr_t *self) {
    if (self == NULL) return;

    // TODO: what cleanup is needed?
    queue_dispose(&self->event_queue);
}



/********* GUI_INPUT *********/
static code_t __gui_input_init(gui_input_t *self, gui_input_config_t *config) {
    validate(self != NULL);

    if (config == NULL) {
        config = &GUI_INPUT_CONFIG();
    }

    validate(config->input_type != GUI_INPUT_TYPE_NONE);
    validate(config->events != GUI_INPUT_EVENT_NONE);
    validate(config->impl != NULL);

    self->input_type = config->input_type;
    self->events = config->events;
    self->impl = config->impl;
    self->flags = config->flags;
    self->impl_update = config->impl_update;
    self->is_enabled = config->is_enabled;
    self->is_active = false;

    event_init(&self->on_input_event);

    return CODE_SUCCESS;
}



/********* GUI_INPUT_BUTTON *********/
static code_t __gui_input_button_handle_event(gui_input_button_t *self, void *src,
    gui_input_event_t event_type, ticks_t last_change) {
    if (self == NULL) {
        return error(CODE_NULL_REF, "gui_input_button_on_pressed_handler: self is NULL");
    }

    if (!self->base.is_enabled) {
        return CODE_UNHANDLED;
    }

    gui_input_button_event_args_t event_args = {
        .base = {
            .input = &self->base,
            .input_type = self->base.input_type,
            .event_type = event_type,
            .impl = &event_args,
            .impl_size = sizeof(gui_input_button_event_args_t),
        },
        .btn = self,
        .src = src,
        .event = event_type,
        .last_change = last_change,
    };

    if (event_type == GUI_INPUT_EVENT_PRESS) {
        if (!has_flags(self->base.events, GUI_INPUT_EVENT_PRESS)) {
            warn("gui_input_button_on_pressed_handler: press is set but self->base.events does not have GUI_INPUT_EVENT_PRESS");
            return CODE_UNHANDLED;
        }
    } else if (event_type == GUI_INPUT_EVENT_RELEASE) {
        if (!has_flags(self->base.events, GUI_INPUT_EVENT_RELEASE)) {
            warn("gui_input_button_on_pressed_handler: release is set but self->base.events does not have GUI_INPUT_EVENT_RELEASE");
            return CODE_UNHANDLED;
        }
    } else if (event_type == GUI_INPUT_EVENT_CLICK) {
        if (!has_flags(self->base.events, GUI_INPUT_EVENT_CLICK)) {
            warn("gui_input_button_on_pressed_handler: click is set but self->base.events does not have GUI_INPUT_EVENT_CLICK");
            return CODE_UNHANDLED;
        }
    }

    self->base.is_active = true;

    event_emit(&self->on_press, &self->base, &event_args.base);

    self->base.is_active = false;

    return CODE_SUCCESS;
}

static void __gui_input_button_on_pressed_handler(event_t *event, void *sender, void *args, void *state) {
    gui_input_button_t *self = (gui_input_button_t *)state;

    if (self == NULL) {
        error(CODE_NULL_REF, "gui_input_button_on_pressed_handler: self is NULL");
        return;
    }

    if (!self->base.is_enabled) {
        return;
    }

    btn_ctrl_t *btn = (btn_ctrl_t *)sender;

    if (btn == NULL) {
        error(CODE_NULL_REF, "gui_input_button_on_pressed_handler: btn is NULL");
        return;
    }

    try(__gui_input_button_handle_event(self, btn, GUI_INPUT_EVENT_PRESS, btn->last_change));
}

static void __gui_input_button_on_released_handler(event_t *event, void *sender, void *args, void *state) {
    gui_input_button_t *self = (gui_input_button_t *)state;

    if (self == NULL) {
        error(CODE_NULL_REF, "gui_input_button_on_pressed_handler: self is NULL");
        return;
    }

    if (!self->base.is_enabled) {
        return;
    }

    btn_ctrl_t *btn = (btn_ctrl_t *)sender;

    if (btn == NULL) {
        error(CODE_NULL_REF, "gui_input_button_on_pressed_handler: btn is NULL");
        return;
    }

    try(__gui_input_button_handle_event(self, btn, GUI_INPUT_EVENT_RELEASE, btn->last_change));
    ticks_t now = hal_get_ticks();

    if (from_ticks(now - btn->last_change, TIME_PREC_MS) < self->click_timing_threshold_ms) {
        try(__gui_input_button_handle_event(self, btn, GUI_INPUT_EVENT_CLICK, btn->last_change));
    }
}

// TODO: support for polling inputs for events? or only use events/event_queue?
static code_t __gui_input_button_update_from_btn_ctrl(gui_input_t *input, ticks_t now, queue_t *event_queue) {
    gui_input_button_t *self = (gui_input_button_t *)input;

    validatec(self != NULL, CODE_NULL_REF);

    if (!self->base.is_enabled) {
        return CODE_UNHANDLED;
    }

    btn_ctrl_t *btn = self->base.impl;
    if (btn == NULL) {
        error(CODE_NULL_REF, "gui_input_button_update_from_btn_ctrl: btn is NULL");
        return CODE_UNHANDLED;
    }

}

code_t gui_input_button_init(gui_input_button_t *self, gui_input_button_config_t *config) {
    validate(self != NULL);

    if (config == NULL) {
        config = &GUI_INPUT_BUTTON_CONFIG();
    }

    if (config->base.impl == NULL) {
        config->base.impl = self;
    }

    config->base.input_type = GUI_INPUT_TYPE_BUTTON;
    config->base.events = GUI_INPUT_EVENT_PRESS | GUI_INPUT_EVENT_RELEASE | GUI_INPUT_EVENT_CLICK;

    __gui_input_init(&self->base, &config->base);

    self->click_timing_threshold_ms = config->click_timing_threshold_ms;

    event_init(&self->on_press);
    event_init(&self->on_release);
    event_init(&self->on_click);
    self->on_press.chain_event = &self->base.on_input_event;
    self->on_release.chain_event = &self->base.on_input_event;
    self->on_click.chain_event = &self->base.on_input_event;

    if (config->on_press_handler != NULL) {
        event_subscribe(&self->on_press, config->on_press_handler, self);
    }
    if (config->on_release_handler != NULL) {
        event_subscribe(&self->on_release, config->on_release_handler, self);
    }

    return CODE_SUCCESS;
}

#if OS_CAPS(IO_CONTROLS)
code_t gui_input_button_init_from_btn(gui_input_button_t *self, btn_ctrl_t *btn, 
    gui_input_button_config_t *config) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(btn != NULL, CODE_NULL_REF);

    if (config == NULL) {
        config = &GUI_INPUT_BUTTON_CONFIG();
    }

    if (config->btn != NULL && config->btn != btn) {
        return error(CODE_INVALID_ARGS, "gui_input_button_init_from_btn: config->btn is not NULL and not the same as btn");
    }
    config->btn = btn;

    event_subscribe(&btn->on_pressed, __gui_input_button_on_pressed_handler, self);
    event_subscribe(&btn->on_released, __gui_input_button_on_released_handler, self);
    
    return gui_input_button_init(self, config);
}
#endif




/********* GUI_INPUT_SCROLLER *********/
static void __gui_input_scroller_rot_vertical_handler(event_t *event, void *sender, void *args, void *state) {
    gui_input_scroller_t *self = (gui_input_scroller_t *)state;

    if (!self->base.is_enabled) {
        return;
    }

    if (!has_flags(self->base.events, GUI_INPUT_EVENT_VERTICAL_SCROLL)) {
        warn("gui_input_scroll_rot_handler: rot_vertical is set but self->base.events does not have GUI_INPUT_EVENT_VERTICAL_SCROLL");
        return;
    }

    rot_ctrl_t *rot = (rot_ctrl_t *)sender;

    if (self == NULL) {
        error(CODE_NULL_REF, "gui_input_scroll_rot_handler: self is NULL");
        return;
    }
    if (rot == NULL) {
        error(CODE_NULL_REF, "gui_input_scroll_rot_handler: rot is NULL");
        return;
    }
    
    self->base.is_active = true;

    gui_input_scroll_event_args_t event_args = {
        .base = {
            .input = &self->base,
            .input_type = self->base.input_type,
            .event_type = GUI_INPUT_EVENT_VERTICAL_SCROLL,
            .impl = &event_args,
            .impl_size = sizeof(gui_input_scroll_event_args_t),
        },
        .scroller = self,
        .src = rot,
        .direction = rot->dir > 0 ? GUI_INPUT_SCROLL_UP : 
            (rot->dir < 0 ? GUI_INPUT_SCROLL_DOWN : GUI_INPUT_SCROLL_NONE),
        .delta.y = rot->dir
    };

    event_emit(&self->on_scroll, &self->base, &event_args.base);

    self->base.is_active = false;
}

static void __gui_input_scroller_rot_horizontal_handler(event_t *event, void *sender, void *args, void *state) {
    gui_input_scroller_t *self = (gui_input_scroller_t *)state;

    if (!self->base.is_enabled) {
        return;
    }

    if (!has_flags(self->base.events, GUI_INPUT_EVENT_HORIZONTAL_SCROLL)) {
        warn("gui_input_scroll_rot_handler: rot_vertical is set but self->base.events does not have GUI_INPUT_EVENT_VERTICAL_SCROLL");
        return;
    }

    rot_ctrl_t *rot = (rot_ctrl_t *)sender;

    if (self == NULL) {
        error(CODE_NULL_REF, "gui_input_scroll_rot_handler: self is NULL");
        return;
    }
    if (rot == NULL) {
        error(CODE_NULL_REF, "gui_input_scroll_rot_handler: rot is NULL");
        return;
    }
    
    self->base.is_active = true;

    gui_input_scroll_event_args_t event_args = {
        .base = {
            .input = &self->base,
            .input_type = self->base.input_type,
            .event_type = GUI_INPUT_EVENT_HORIZONTAL_SCROLL,
            .impl = &event_args,
            .impl_size = sizeof(gui_input_scroll_event_args_t),
        },
        .scroller = self,
        .src = rot,
        .direction = rot->dir > 0 ? GUI_INPUT_SCROLL_RIGHT : 
            (rot->dir < 0 ? GUI_INPUT_SCROLL_LEFT : GUI_INPUT_SCROLL_NONE),
        .delta.x = rot->dir
    };

    event_emit(&self->on_scroll, &self->base, &event_args.base);

    self->base.is_active = false;
}

code_t gui_input_scroller_init(gui_input_scroller_t *self, gui_input_scroll_direction_t directions, 
    gui_input_scroller_config_t *config) {
    validate(self != NULL);

    if (config == NULL) {
        config = &GUI_INPUT_SCROLLER_CONFIG();
    }

    self->directions = directions;

    if (config->base.impl == NULL) {
        config->base.impl = self;
    }

    __gui_input_init(&self->base, &config->base);

    event_init(&self->on_scroll);
    self->on_scroll.chain_event = &self->base.on_input_event;

    if (config->on_scroll_handler != NULL) {
        event_subscribe(&self->on_scroll, config->on_scroll_handler, self);
    }

    return CODE_SUCCESS;
}

#if OS_CAPS(IO_CONTROLS)

code_t gui_input_scroller_init_from_rot(gui_input_scroller_t *self, rot_ctrl_t *rot_vertical, rot_ctrl_t *rot_horizontal, gui_input_scroller_config_t *config) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(rot_vertical != NULL || rot_horizontal != NULL, CODE_NULL_REF);
    
    if (config == NULL) {
        config = &GUI_INPUT_SCROLLER_CONFIG();
    }
    
    gui_input_scroll_direction_t directions = GUI_INPUT_SCROLL_NONE;

    if (config->rot_vertical != NULL && config->rot_vertical != rot_vertical) {
        return error(CODE_INVALID_ARGS, "gui_input_scroll_init_from_rot: config->rot is not NULL and not the same as rot");
    } else if (config->rot_horizontal != NULL && config->rot_horizontal != rot_horizontal) {
        return error(CODE_INVALID_ARGS, "gui_input_scroll_init_from_rot: config->rot is not NULL and not the same as rot");
    } else if (config->btn_up != NULL || config->btn_down != NULL) {
        return error(CODE_INVALID_ARGS, "gui_input_scroll_init_from_rot: config->btn_up or config->btn_down is not NULL");
    }
    
    config->rot_vertical = rot_vertical;
    config->rot_horizontal = rot_horizontal;

    config->base.input_type = GUI_INPUT_TYPE_SCROLLER;

    if (config->rot_vertical != NULL) {
        config->base.events = GUI_INPUT_EVENT_VERTICAL_SCROLL;
        directions |= GUI_INPUT_SCROLL_UP | GUI_INPUT_SCROLL_DOWN;
        event_subscribe(&config->rot_vertical->on_rotate, __gui_input_scroller_rot_vertical_handler, self);
    } else if (config->rot_horizontal != NULL) {
        config->base.events = GUI_INPUT_EVENT_HORIZONTAL_SCROLL;
        directions |= GUI_INPUT_SCROLL_LEFT | GUI_INPUT_SCROLL_RIGHT;
        event_subscribe(&config->rot_horizontal->on_rotate, __gui_input_scroller_rot_horizontal_handler, self);
    }
    
    return gui_input_scroller_init(self, directions, config);
}

#endif

#endif