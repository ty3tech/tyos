#pragma once

#include "t3/gui/nuklear/__nuklear_inc.h"

NK_API struct nk_context *nk_get_current_context(void);
NK_API void nk_input_selection(struct nk_context *ctx, short delta);
NK_API nk_bool nk_input_is_widget_selected(const struct nk_input *i);
NK_API nk_bool nk_input_was_widget_selected(const struct nk_input *i);
