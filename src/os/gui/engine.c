#include "t3/core.h"
#include "t3/gui/core.h"
#include "t3/gui/theme.h"
#include "t3/gui/immediate.h"


#if OS_CAPS(GUI_CORE)

#define GUI_WARN_ON_INVALID_STATE 1

static gui_color_theme_t *default_color_theme = NULL;


void gui_interface_init(gui_interface_t *self, gui_mode_t mode) {
    self->mode = mode;
    self->impl = NULL;
}

code_t gui_engine_init(gui_engine_t *self, gui_interface_t *iface, canvas_t *canvas, gui_scene_t *initial_scene) {
    validate(self != NULL);
    validate(iface != NULL);

    self->iface = iface;
    self->canvas = canvas;
    self->scene = NULL;
    self->user_callbacks.on_before_scene_draw = NULL;
    self->user_callbacks.on_after_scene_draw = NULL;
    if (initial_scene != NULL) {
        gui_engine_set_scene(self, initial_scene);
    }
    return CODE_SUCCESS;
}

code_t gui_engine_update(gui_engine_t *self) {
#if GUI_WARN_ON_INVALID_STATE
    if (self->scene == NULL) {
        warn("gui_engine_update: scene is NULL");
        return CODE_NULL_REF;
    }
#endif
    if (self->scene != NULL && self->scene->on_scene_update != NULL) {
        return self->scene->on_scene_update(self->scene);
    } else {
        return CODE_UNHANDLED;
    }
}

code_t gui_engine_draw(gui_engine_t *self) {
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

    return CODE_SUCCESS;
}

code_t gui_engine_set_scene(gui_engine_t *self, gui_scene_t *scene) {
    validate(self != NULL);
    // validate(scene == NULL || scene->impl != NULL);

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
        self->scene->bounds = rect2_to_bounds2(&self->canvas->surface->rect);
        if (self->scene->on_scene_enter != NULL) {
            try_fail(self->scene->on_scene_enter(self->scene));
        }
    } else {
        debug("gui_engine_set_scene: scene is NULL");
    }
    return CODE_SUCCESS;
}

void gui_engine_dispose(gui_engine_t *self) {
    self->canvas = NULL;
    self->iface = NULL;
    // TODO: dispose scenes here? or let the caller handle it?
    // TODO: should we add scenes to the engine so it has a complete list of scenes?
    gui_engine_set_scene(self, NULL);
}


code_t gui_scene_init(gui_scene_t *self, char *name, gui_color_theme_t *theme, gui_scene_handler_t on_scene_enter,
    gui_scene_handler_t on_scene_exit, gui_scene_handler_t on_scene_update, gui_scene_handler_t on_scene_draw,
    gui_scene_handler_t on_scene_dispose) {
    self->name = name;
    self->theme = theme;
    self->on_scene_enter = on_scene_enter;
    self->on_scene_exit = on_scene_exit;
    self->on_scene_update = on_scene_update;
    self->on_scene_draw = on_scene_draw;
    self->on_scene_dispose = on_scene_dispose;
    self->bounds = BOUNDS2(0, 0, 0, 0, ANCHOR_TOP_LEFT);

    if (self->theme == NULL) {
        if (default_color_theme == NULL) {
            default_color_theme = mem->alloc(sizeof(gui_color_theme_t));
            *default_color_theme = GUI_COLOR_THEME_DEFAULT();
        }
        self->theme = default_color_theme;
    }
    
    return CODE_SUCCESS;
}

bool gui_scene_is_active(gui_scene_t *self) {
    return self->engine != NULL && self->engine->scene == self;
}


#endif