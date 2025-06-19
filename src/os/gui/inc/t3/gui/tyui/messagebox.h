#pragma once

#include "t3/gui/core.h"
#include "t3/gui/tyui/button.h"


#if OS_CAPS(GUI_TYUI)

typedef enum {
    TYUI_MESSAGEBOX_TYPE_DEBUG,
    TYUI_MESSAGEBOX_TYPE_INFO,
    TYUI_MESSAGEBOX_TYPE_WARNING,
    TYUI_MESSAGEBOX_TYPE_ERROR,
    TYUI_MESSAGEBOX_TYPE_CONFIRM,
    TYUI_MESSAGEBOX_TYPE_CUSTOM,
} tyui_messagebox_type_t;

typedef enum {
    TYUI_MESSAGEBOX_ACTION_NONE = 0,
    TYUI_MESSAGEBOX_ACTION_OK = 1,
    TYUI_MESSAGEBOX_ACTION_CANCEL = 2,
    TYUI_MESSAGEBOX_ACTION_YES = 4,
    TYUI_MESSAGEBOX_ACTION_NO = 8,
    TYUI_MESSAGEBOX_ACTION_CUSTOM = 16,
    TYUI_MESSAGEBOX_ACTION_OK_CANCEL = TYUI_MESSAGEBOX_ACTION_OK | TYUI_MESSAGEBOX_ACTION_CANCEL,
    TYUI_MESSAGEBOX_ACTION_YES_NO = TYUI_MESSAGEBOX_ACTION_YES | TYUI_MESSAGEBOX_ACTION_NO,
    TYUI_MESSAGEBOX_ACTION_YES_NO_CANCEL = TYUI_MESSAGEBOX_ACTION_YES | TYUI_MESSAGEBOX_ACTION_NO | TYUI_MESSAGEBOX_ACTION_CANCEL,
} tyui_messagebox_action_t;

typedef void (*messagebox_action_handler_t)(tyui_messagebox_action_t action, void *user_data);

typedef struct {
    // margin around the outside of the messagebox
    dim_t margin;
    // padding around the interior messagebox content
    dim_t padding;
    color_t bg;
    gui_border_theme_t border;
    uint8_t corner_radius;
    gui_text_theme_t message_text;
    struct {
        tyui_button_theme_t ok;
        tyui_button_theme_t cancel;
        tyui_button_theme_t yes;
        tyui_button_theme_t no;
        // for custom actions, if any are provided without a specific theme
        tyui_button_theme_t custom; 
    } buttons;
    struct {
        color_t bg;
        gui_border_theme_t border;
        gui_text_theme_t text;
    } title;
} tyui_messagebox_theme_t;
#define TYUI_MESSAGEBOX_THEME_DARK \
    .margin = 10, \
    .padding = 5, \
    .bg = GRAYSCALE(30), \
    .border = { .color = GRAYSCALE(150), .thickness = 1 }, \
    .corner_radius = 8, \
    .message_text = { .color = GRAYSCALE(200), .font_size = 16, .font_family = FONT_FAMILY_ROBOTO_REGULAR }, \
    .buttons = { \
        .ok = TYUI_BUTTON_THEME(DARK), \
        .cancel = TYUI_BUTTON_THEME(DARK), \
        .yes = TYUI_BUTTON_THEME(DANGER), \
        .no = TYUI_BUTTON_THEME(DARK), \
        .custom = TYUI_BUTTON_THEME(DARK), \
    }, \
    .title = { \
        .bg = GRAYSCALE(50), \
        .border = { .color = GRAYSCALE(200), .thickness = 1 }, \
        .text = { .color = GRAYSCALE(255), .font_size = 18, .font_family = FONT_FAMILY_ROBOTO_BOLD } \
    }
#define TYUI_MESSAGEBOX_THEME(_name, ...) CONFIG(tyui_messagebox_theme_t, TYUI_MESSAGEBOX_THEME_##_name OPT_VARGS(__VA_ARGS__))
#define TYUI_MESSAGEBOX_THEME_DEFAULT(...) TYUI_MESSAGEBOX_THEME(DARK OPT_VARGS(__VA_ARGS__))

typedef struct {
    char *text;
    messagebox_action_handler_t handler;
    // optional theme for the button, if NULL, the default theme will be used
    tyui_button_theme_t *theme;
    tyui_messagebox_action_t action;
    void *user_data;
} tyui_messagebox_btn_t;

typedef struct {
    tyui_messagebox_type_t type;
    tyui_messagebox_action_t actions;
    messagebox_action_handler_t yes_action;
    messagebox_action_handler_t no_action;
    messagebox_action_handler_t cancel_action;
    messagebox_action_handler_t ok_action;
    char *title;
    char *message;
    void *user_data;
    bounds2_t bounds;
    tyui_messagebox_theme_t *theme;
    // optional array of custom buttons. if NULL, default buttons will be used based on the action type
    tyui_messagebox_btn_t **buttons; 
    slen_t buttons_count;
    sindex_t selected_button; // index of the currently selected button, if any
    bool button_pressed;
} tyui_messagebox_params_t;
#define TYUI_MESSAGEBOX_PARAMS_DEFAULT \
    .type = TYUI_MESSAGEBOX_TYPE_INFO, \
    .actions = TYUI_MESSAGEBOX_ACTION_OK, \
    .title = NULL, \
    .message = NULL, \
    .yes_action = NULL, \
    .no_action = NULL, \
    .cancel_action = NULL, \
    .ok_action = NULL, \
    .user_data = NULL, \
    .bounds = {0}, \
    .buttons = NULL, \
    .buttons_count = 0, \
    .selected_button = -1, \
    .button_pressed = false
#define TYUI_MESSAGEBOX_PARAMS(...) CONFIG(tyui_messagebox_params_t, TYUI_MESSAGEBOX_PARAMS_DEFAULT OPT_VARGS(__VA_ARGS__))


code_t tyui_messagebox_draw(canvas_t *canvas, tyui_messagebox_params_t *params);
code_t tyui_messagebox_hide();

#endif
