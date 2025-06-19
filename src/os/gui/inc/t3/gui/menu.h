#pragma once

#include "t3/core.h"
#include "t3/containers/arraylist.h"
#include "t3/core/events.h"
#include "t3/gui/fonts/font_awesome.h"


typedef struct __menu_item menu_item_t;
typedef struct __menu_state menu_state_t;
typedef struct __menu menu_t;

typedef code_t(*menu_action_t)(struct __menu_item *self);


typedef struct __menu_item {
    char *title;
    char *description;
    int index;
    menu_item_t *parent;
    menu_item_t **children;
    slen_t child_count;
    sindex_t selected_child_index;
    menu_action_t action;
    uint32_t icon;
    menu_t *menu;
    uint32_t flags;
    impl_t impl;
} menu_item_t;

typedef struct {
    char *description;
    menu_action_t action;
    menu_t *menu;
    menu_item_t *parent;
    menu_item_t **children;
    slen_t child_count;
    fa_icon_t icon;
    uint32_t flags;
    impl_t impl;
} menu_item_config_t;
#define MENU_ITEM_CONFIG_DEFAULT \
    .description = NULL, \
    .action = NULL, \
    .parent = NULL, \
    .children = NULL, \
    .child_count = 0, \
    .icon = FA_ICON_NONE, \
    .flags = 0, \
    .impl = NULL
#define MENU_ITEM_CONFIG(...) CONFIG(menu_item_config_t, MENU_ITEM_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

typedef struct __menu_state {
    menu_t *menu;
    bool is_menu_active;
    menu_item_t *active_menu;
    menu_item_t *selected_menu;
    sindex_t selected_index;
    int menu_scroll;
} menu_state_t;

typedef struct __menu {
    menu_state_t state;
    arraylist_t root_items;
#if OS_CAPS(CORE_EVENTS)
    event_t on_navigate;
    event_t on_load_menu_item;
    event_t on_select_menu_item;
    event_t on_show_request;
    event_t on_hide_request;
#else
    menu_action_t on_load_menu_item;
    bool(*on_select_menu_item)(menu_t *self, int selected_index);
    bool(*on_navigate)(menu_t *self, int delta);
    menu_action_t on_show_request;
#endif
    impl_t impl;
} menu_t;

typedef struct {
    menu_item_t **root_items;
    slen_t root_item_count;
    impl_t impl;
#if OS_CAPS(CORE_EVENTS)
    event_handler_t on_load_menu_item;
    event_handler_t on_select_menu_item;
    event_handler_t on_navigate;
    event_handler_t on_show_request;
    event_handler_t on_hide_request;
#else
    bool(*on_select_menu_item)(menu_t *self, int selected_index);
    bool(*on_navigate)(menu_t *self, int delta);
    menu_action_t on_load_menu_item;
    menu_action_t on_show_request;
    menu_action_t on_hide_request;
#endif
} menu_config_t;
#define MENU_CONFIG_DEFAULT \
    .root_items = NULL, \
    .root_item_count = 0, \
    .impl = NULL, \
    .on_load_menu_item = NULL, \
    .on_select_menu_item = NULL, \
    .on_navigate = NULL, \
    .on_show_request = NULL, \
    .on_hide_request = NULL
#define MENU_CONFIG(...) CONFIG(menu_config_t, MENU_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

// typedef struct {
//     arraylist_t *root_items;
//     menu_item_t *active_menu;
//     int selected_index;
// } menu_t;

void menu_init(menu_t *self, menu_config_t *config);
menu_item_t *menu_nav_back(menu_t *self);
void *menu_navigate(menu_t *self, int8_t dir);
code_t menu_show(menu_t *self);
code_t menu_hide(menu_t *self);
code_t menu_add_item(menu_t *self, menu_item_t *item);
code_t menu_remove_item(menu_t *self, menu_item_t *item);

void menu_state_init(menu_state_t *self, menu_t *menu);

menu_item_t *menu_item_create(char *title, menu_item_config_t *config);
code_t menu_item_init(menu_item_t *self, char *title, menu_item_config_t *config);
menu_item_t *menu_item_create_child(menu_item_t *self, char *title, menu_item_config_t *config);
// initializes and adds a child menu item to the end of the parent menu
code_t menu_item_init_child(menu_item_t *self, menu_item_t *child, char *title, menu_item_config_t *config);
code_t menu_item_add_child(menu_item_t *self, menu_item_t *child);
code_t menu_item_insert_child(menu_item_t *self, menu_item_t *child, int index);
code_t menu_item_remove_child(menu_item_t *self, menu_item_t *child);
code_t menu_item_activate(menu_item_t *self);
// is this the active parent menu item? if so, the current list of menu items will be
// the children of this menu item
bool menu_item_is_active(menu_item_t *self);
// if the menu item it is selected, it is not active but is highlighted/hovered/etc. and
// will be activated when the user presses the select button
bool menu_item_is_selected(menu_item_t *self);
