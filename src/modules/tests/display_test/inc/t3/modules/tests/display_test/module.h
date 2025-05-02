#pragma once

#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/os.h"
#include "t3/sys/modules.h"
#include "t3/sys/os.h"
#include "t3/sys/messages.h"
#include "t3/io/uart.h"
#include "t3/gui/canvas.h"
#include "t3/gui/core.h"
#include "t3/gui/theme.h"
#include "t3/perf.h"
#include "t3/ic/displays/display.h"
#if GUI_MODE_DEFAULT == GUI_MODE_IMMEDIATE
#include "t3/gui/nuklear.h"
#elif GUI_MODE_DEFAULT == GUI_MODE_RETAINED
#include "t3/gui/elements.h"
#endif


#define PROF_GROUP "DISPLAY_TEST"



typedef struct {
    module_t base;
    display_t display;
    gui_engine_t gui;
    gui_color_theme_t theme;
#if GUI_MODE_DEFAULT == GUI_MODE_IMMEDIATE
    nuklear_interface_t nuke;
#elif GUI_MODE_DEFAULT == GUI_MODE_RETAINED
    gui_interface_elements_t elements;
#endif
    gui_interface_t *iface;
} display_test_module_t;


extern display_test_module_t display_test_mod;
extern canvas_t canvas;

extern float fps;
extern float dps;
extern len_t dpf;
extern frame_t frame_count;
extern float elapsed_total;
extern prop_t *fps_prop;
extern prop_t *dps_prop;
extern prop_t *dpf_prop;
extern prop_t *frame_count_prop;
extern prop_t *elapsed_total_prop;
extern color_t fill_color;


code_t display_test_init();
code_t display_test_get_streams(stream_t **send, stream_t **recv);
code_t display_test_start();
code_t display_test_update();
code_t display_test_stop();
code_t display_test_enable(bool enabled);

void shape_test_init();
void shape_test_update();

void gui_test_init();
void gui_test_update();

void font_test_init();
void font_test_update();