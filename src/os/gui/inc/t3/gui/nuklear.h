#pragma once


#include "t3/core.h"
#include "t3/math.h"
#include "t3/core/mem.h"
#include "t3/gui/drawing.h"
#include "t3/gui/canvas.h"


typedef struct {
    canvas_t *canvas;
} nuklear_interface_t;



#include "t3/gui/lib/__nuklear.h"
#include "t3/lib/nuklear.h"




code_t nuklear_init(nuklear_interface_t *interface);
code_t nuklear_draw(struct nk_context *ctx, canvas_t *canvas);


