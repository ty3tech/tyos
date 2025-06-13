#pragma once


#include "t3/core.h"
#include "t3/math.h"
#include "t3/core/mem.h"
#include "t3/gui/drawing.h"
#include "t3/gui/canvas.h"
#include "t3/gui/immediate.h"


#if OS_CAPS(GUI_NUKLEAR)
#if CFG(GUI_MODE) == GUI_MODE_IMMEDIATE

// #include "nuklear_internal.h"
#include "t3/gui/nuklear/__nuklear_overrides.h"
#include "t3/gui/nuklear/__nuklear_inc.h"
#include "t3/gui/nuklear/__nuklear_extensions.h"


typedef struct __nuklear_interface nuklear_interface_t;

typedef struct __nuklear_scene nuklear_scene_t;

typedef code_t (*nuklear_scene_fn)(nuklear_scene_t *scene);
typedef gui_input_handler_result_t (*nuklear_input_fn)(nuklear_interface_t *interface, gui_input_mgr_t *input_mgr, nuklear_scene_t *scene);

typedef struct __nuklear_interface {
    gui_interface_immediate_t base;
    struct nk_context ctx;
    struct nk_allocator alloc;
    struct nk_user_font usr_font;
    canvas_t *canvas;
    stopwatch_t *clk;
    nuklear_input_fn handle_input;
} nuklear_interface_t;

typedef struct __nuklear_scene {
    gui_scene_immediate_t base;
    nuklear_interface_t *iface;
    nuklear_scene_fn update;
    nuklear_scene_fn draw;
    nuklear_scene_fn on_enter;
    nuklear_scene_fn on_exit;
    nuklear_scene_fn on_dispose;
    nuklear_input_fn handle_input;
} nuklear_scene_t;

typedef struct {
    gui_theme_t *theme;
    nuklear_scene_fn draw_handler;
    nuklear_scene_fn update_handler;
    nuklear_scene_fn scene_enter_handler;
    nuklear_scene_fn scene_exit_handler;
    nuklear_scene_fn scene_dispose_handler;
    nuklear_input_fn scene_input_handler;
} nuklear_scene_config_t;
#define NUKLEAR_SCENE_CONFIG_DEFAULT \
    .theme = NULL, \
    .draw_handler = NULL, \
    .update_handler = NULL, \
    .scene_enter_handler = NULL, \
    .scene_exit_handler = NULL, \
    .scene_dispose_handler = NULL, \
    .scene_input_handler = NULL
#define NUKLEAR_SCENE_CONFIG(...) CONFIG(nuklear_scene_config_t, NUKLEAR_SCENE_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

code_t nuklear_init(nuklear_interface_t *interface, canvas_t *canvas, nuklear_input_fn handle_input);
code_t nuklear_set_canvas(nuklear_interface_t *interface, canvas_t *canvas);
code_t nuklear_draw(struct nk_context *ctx, canvas_t *canvas);

code_t nuklear_scene_init(nuklear_scene_t *self, nuklear_interface_t *interface, char *name, nuklear_scene_config_t *config);

struct nk_color color_channels_to_nk(color_channels_t *channels);
struct nk_color color_to_nk(color_t color, color_mode_t color_mode);
color_t color_from_nk(struct nk_color, color_mode_t color_mode);

bool nk_push_font_size(struct nk_context *ctx, font_size_t size);    
bool nk_pop_font_size(struct nk_context *ctx);

const struct nk_user_font *nk_peek_font(struct nk_context *ctx);
bool nk_push_font(struct nk_context *ctx, font_t *font);
bool nk_pop_font(struct nk_context *ctx);

void nuklear_set_theme(struct nk_context *ctx, color_theme_t theme);



__decl_initializer__(nuklear);



#endif
#endif
