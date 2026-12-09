#include "t3/core.h"
#include "t3/gui/core.h"
#include "t3/gui/theme.h"
#include "t3/gui/immediate.h"
#include "t3/gui/input.h"


#if OS_CAPS(GUI_CORE)

#define GUI_WARN_ON_INVALID_STATE 1

static gui_theme_t *default_color_theme = NULL;


void gui_interface_init(gui_interface_t *self, gui_mode_t mode) {
    self->mode = mode;
    self->impl = NULL;
    self->dispose = NULL;
}

code_t gui_engine_init(gui_engine_t *self, gui_interface_t *iface, canvas_t *canvas, gui_engine_config_t *config) {
    validate(self != NULL);
    validate(iface != NULL);

    if (config == NULL) {
        config = &GUI_ENGINE_CONFIG();
    }

    self->iface = iface;
    self->canvas = canvas;
    self->scene = NULL;
    self->user_callbacks.on_before_scene_draw = config->on_before_scene_draw;
    self->user_callbacks.on_after_scene_draw = config->on_after_scene_draw;
    self->user_callbacks.on_begin_scene = config->on_begin_scene;
    self->user_callbacks.on_end_scene = config->on_end_scene;

    if (config->initial_scene != NULL) {
        gui_engine_set_scene(self, config->initial_scene);
    }

#if OS_CAPS(GUI_INPUT)
    self->input_mgr = NULL;
    self->user_callbacks.on_handle_input = config->on_handle_input;
    if (config->input_mgr != NULL) {
        gui_engine_set_input_mgr(self, config->input_mgr);
    }
#endif

    return CODE_SUCCESS;
}

code_t gui_engine_lock(gui_engine_t *self) {
    validate(self != NULL);

    if (self->is_locked) {
        return CODE_NO_CHANGE;
    }

    self->is_locked = true;

    return CODE_SUCCESS;
}

code_t gui_engine_unlock(gui_engine_t *self) {
    validate(self != NULL);

    if (!self->is_locked) {
        return CODE_NO_CHANGE;
    }

    self->is_locked = false;

    return CODE_SUCCESS;
}

#if OS_CAPS(GUI_INPUT)
code_t gui_engine_set_input_mgr(gui_engine_t *self, gui_input_mgr_t *input_mgr) {
    validate(self != NULL);

    if (input_mgr == self->input_mgr) {
        return CODE_NO_CHANGE;
    }

    if (self->input_mgr != NULL) {
        if (input_mgr != NULL) {
            warn("gui_engine_set_input_mgr: input_mgr is already set to %p and will be disposed. you can clear the existing mgr by calling gui_engine_set_input_mgr with NULL", self->input_mgr);
        }
        gui_input_mgr_dispose(self->input_mgr);
        self->input_mgr = NULL;
    }

    self->input_mgr = input_mgr;

    return CODE_SUCCESS;
}

code_t gui_engine_add_input_handler(gui_engine_t *self, gui_input_handler_t *handler) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(handler != NULL, CODE_NULL_REF);

    if (self->input_mgr == NULL) {
        warn("gui_engine_add_input_handler: input_mgr is NULL, cannot add handler");
        return CODE_NULL_REF;
    }

    return gui_input_mgr_add_handler(self->input_mgr, handler);
}

code_t gui_engine_remove_input_handler(gui_engine_t *self, gui_input_handler_t *handler) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(handler != NULL, CODE_NULL_REF);

    if (self->input_mgr == NULL) {
        warn("gui_engine_add_input_handler: input_mgr is NULL, cannot add handler");
        return CODE_NULL_REF;
    }

    return gui_input_mgr_remove_handler(self->input_mgr, handler);
}
#endif

code_t gui_engine_update(gui_engine_t *self) {
    if (self->is_locked) {
        return CODE_LOCKED;
    }

#if GUI_WARN_ON_INVALID_STATE
    if (self->scene == NULL) {
        warn("gui_engine_update: scene is NULL");
        return CODE_NULL_REF;
    }
#endif

    if (self->user_callbacks.on_begin_scene != NULL) {
        try_fail(self->user_callbacks.on_begin_scene(self->scene));
    }

#if OS_CAPS(GUI_INPUT)
    if (self->input_mgr != NULL) {
        try_fail(gui_input_mgr_update(self->input_mgr));

        // TODO: some input handlers can change the scene or other actions that should invalidate
        // any remaining input events in the queue, as they may not be relevant anymore or worse they
        // may cause unexpected behavior if processed after the scene has changed, etc.
        // right now this happens inside the input_mgr, which has no reference to the engine or scene,
        // so it cannot make decisions based on the current scene or engine state.
        // this may be handled now using the GUI_INPUT_HANDLER_RESULT_INVALIDATE_QUEUE result...

        // TODO: revisit all of these different input handlers and maybe consolidate into one system?
        gui_input_handler_result_t handler_result = GUI_INPUT_HANDLER_RESULT_UNHANDLED;
        if (self->scene != NULL && self->scene->on_scene_handle_input != NULL) {
            // scene specific input handler has a chance to handle input and cancel the default input handling
            handler_result = self->scene->on_scene_handle_input(self->scene, self->input_mgr);
        }

        if (self->user_callbacks.on_handle_input != NULL && handler_result != GUI_INPUT_HANDLER_RESULT_CONSUMED) {
            handler_result = self->user_callbacks.on_handle_input(self, self->input_mgr);
        }

        // TODO: should this happen before or after the scene/user input handlers?
        if (handler_result != GUI_INPUT_HANDLER_RESULT_CONSUMED) {
            try(gui_input_mgr_handle_input(self->input_mgr));
        }
    }
#endif

    if (self->scene != NULL && self->scene->on_scene_update != NULL) {
        return self->scene->on_scene_update(self->scene);
    } else {
        return CODE_UNHANDLED;
    }
}

code_t gui_engine_draw(gui_engine_t *self) {
    if (self->is_locked) {
        return CODE_LOCKED;
    }
    
#if GUI_WARN_ON_INVALID_STATE
    if (self->scene == NULL) {
        warn("gui_engine_draw: scene is NULL");
        return CODE_UNHANDLED;
    }

    if (self->scene->on_scene_draw == NULL) {
        warn("gui_engine_draw: scene->on_scene_draw is NULL");
        return CODE_UNHANDLED;
    }
#endif

    if (self->user_callbacks.on_before_scene_draw != NULL) {
        try_fail(self->user_callbacks.on_before_scene_draw(self->scene));
    }

    try_fail(self->scene->on_scene_draw(self->scene));

    if (self->user_callbacks.on_after_scene_draw != NULL) {
        try_fail(self->user_callbacks.on_after_scene_draw(self->scene));
    }

    if (self->user_callbacks.on_end_scene != NULL) {
        try_fail(self->user_callbacks.on_end_scene(self->scene));
    }

    return CODE_SUCCESS;
}

code_t gui_engine_set_scene(gui_engine_t *self, gui_scene_t *scene) {
    validate_not_null(self);

    if (self->is_locked) {
        return CODE_LOCKED;
    }

    if (scene == self->scene) {
        warn("gui_engine_set_scene: scene is already set to %s", scene == NULL ? "(none)" : scene->name);
        return CODE_NO_CHANGE;
    }
    
    if (self->scene != NULL) {
        debug("gui_engine_set_scene: exiting previous scene: %s", self->scene->name);
        // TODO: scene end handler?
        if (self->scene->on_scene_exit != NULL) {
            try_fail(self->scene->on_scene_exit(self->scene));
        }
        self->scene->bounds = (bounds2_t){0};
        self->scene->engine = NULL;
    }
    self->scene = scene;
    // TODO: scene begin handler?
    if (self->scene != NULL) {
        debug("gui_engine_set_scene: entering new scene: %s", self->scene->name);
        self->scene->engine = self;
        // TODO: allow custom bounds for the scene? need to track somehow if the scene is using the full canvas bounds or a custom one
        if (self->canvas != NULL) {
            self->scene->bounds = rect2_to_bounds2(&self->canvas->surface->rect, ANCHOR_TOP_LEFT);
            if (self->scene->on_scene_enter != NULL) {
                try_fail(self->scene->on_scene_enter(self->scene));
            }
        } else {
            error(CODE_INVALID_STATE, "gui_engine_set_scene: canvas is NULL, cannot set scene bounds");
        }
    } else {
        debug("gui_engine_set_scene: scene is NULL");
    }
    return CODE_SUCCESS;
}

code_t gui_engine_dispose(gui_engine_t *self) {
    if (self->is_locked) {
        return error(CODE_LOCKED, "gui_engine_dispose: engine is locked");
    }

    if (self->iface != NULL && self->iface->dispose != NULL) {
        self->iface->dispose(self->iface);
    }

    self->canvas = NULL;
    self->iface = NULL;
    // TODO: dispose scenes here? or let the caller handle it?
    // TODO: should we add scenes to the engine so it has a complete list of scenes?
    return gui_engine_set_scene(self, NULL);
}


code_t gui_scene_init(gui_scene_t *self, char *name, gui_scene_config_t *config) {
    validate_not_null(self);

    if (config == NULL) {
        config = &GUI_SCENE_CONFIG();
    }
    
    self->name = name;
    self->gui_type = config->gui_type;
    self->theme = config->theme;
    self->on_scene_enter = config->on_scene_enter;
    self->on_scene_exit = config->on_scene_exit;
    self->on_scene_update = config->on_scene_update;
    self->on_scene_draw = config->on_scene_draw;
    self->on_scene_dispose = config->on_scene_dispose;
#if OS_CAPS(GUI_INPUT)
    self->on_scene_handle_input = config->on_scene_handle_input;
#endif
    self->bounds = config->bounds;
    self->impl = config->impl;

    if (self->theme == NULL) {
        if (default_color_theme == NULL) {
            default_color_theme = mem->alloc(sizeof(gui_theme_t));
            *default_color_theme = GUI_THEME_DEFAULT();
        }
        self->theme = default_color_theme;
    }
    
    return CODE_SUCCESS;
}

bool gui_scene_is_active(gui_scene_t *self) {
    return self->engine != NULL && self->engine->scene == self;
}

canvas_t *gui_scene_get_canvas(gui_scene_t *self) {
    if (self == NULL || self->engine == NULL) {
        return NULL;
    }
    return self->engine->canvas;
}

code_t gui_scene_set_engine(gui_scene_t *self, gui_engine_t *engine) {
    validatec(self != NULL, CODE_NULL_REF);

    if (self->engine == engine) {
        return CODE_NO_CHANGE;
    }
    
    self->engine = engine;

    bounds2_t canvas_bounds;

    if (self->engine == NULL) {
        canvas_bounds = BOUNDS2_EMPTY;
    } else {
        // default to full canvas bounds?
        canvas_bounds = rect2_to_bounds2(&self->engine->canvas->surface->rect, ANCHOR_TOP_LEFT);
    }

    try_fail(gui_scene_set_bounds(self, &canvas_bounds));
        gui_scene_set_bounds(self, &canvas_bounds);

    return CODE_SUCCESS;
}

code_t gui_scene_set_bounds(gui_scene_t *self, bounds2_t *bounds) {
    validatec(self != NULL, CODE_NULL_REF);

    rect2_t other_rect = bounds2_to_rect2(bounds);
    if (!rect2_contains(&self->engine->canvas->surface->rect, &other_rect)) {
        // TODO: clamp to canvas bounds? fail?
        warn("gui_scene_set_bounds: bounds are outside canvas");
    }

    self->bounds = *bounds;

    return CODE_SUCCESS;
}

code_t gui_scene_dispose(gui_scene_t *self) {
    validate_not_null(self);

    if (self->engine != NULL && self->engine->scene == self) {
        if_not_try(gui_engine_set_scene(self->engine, NULL)) {
            // make sure the engine ptr didn't get cleared by gui_engine_set_scene
            // before forcing it's scene pointer to NULL if set_scene failed
            if (self->engine != NULL) {
                self->engine->scene = NULL;
            }
        }
    }

    if (self->on_scene_dispose != NULL) {
        return self->on_scene_dispose(self);
    } else {
        return CODE_SUCCESS;
    }
}

#endif