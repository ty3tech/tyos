#pragma once


#include "t3/ic/displays/core.h"
#include "t3/core/bin.h"
#include "t3/io/dma.h"
#include "t3/core/time.h"
#include "t3/gui/color.h"


#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)

#define FRAME_BUF_MAX_BUFFERS 2

typedef struct __frame_buf {
    bin_writer_t writer;
    bin_reader_t reader;
    ibuf_t *buffers[FRAME_BUF_MAX_BUFFERS];
    ibuf_t *write_buffer;
    ibuf_t *read_buffer;
    size_t buffer_offset;
    drawing_surface_t surface;
    struct __display *display;
    int16_t bytes_per_px;
    display_dim_t width;
    display_dim_t height;
    drawing_surface_rotation_t rotation;
    bool is_locked[2];
    bool is_write_pending;
#if OS_CAPS(CORE_EVENTS)
    event_t write_complete;
    event_t rotation_changed;
    event_t buffer_swapped;
#endif
#if OS_CAPS_AND(IO_DMA, IO_IRQ)
    dma_channel_t *dma;
    bool auto_update_dma;
    bool is_dma_writing;
    timed_func_t *auto_update_func;
#endif
} frame_buf_t;

typedef struct __frame_buf_config {
    ibuf_t *buffers[2];
    size_t buffer_offset;
    bool double_buffer;
    drawing_surface_rotation_t rotation;
    struct __display *display;
#if OS_CAPS(IO_DMA)
    bool use_dma;
    bool auto_update_dma;
    timed_func_t *auto_update_func;
    dma_channel_t *dma;
#endif
} frame_buf_config_t;

#if OS_CAPS_AND(IO_DMA)
#define FRAME_BUF_CONFIG_DEFAULTS \
    .buffers = {NULL, NULL}, \
    .buffer_offset = 0, \
    .double_buffer = false, \
    .rotation = DRAWING_SURFACE_ROTATION_0, \
    .display = NULL, \
    .use_dma = true, \
    .dma = NULL, \
    .auto_update_dma = false
#else
#define FRAME_BUF_CONFIG_DEFAULTS \
    .buffers = {NULL, NULL}, \
    .double_buffer = false, \
    .rotation = DRAWING_SURFACE_ROTATION_0, \
    .display = NULL
#endif

#define FRAME_BUF_CONFIG(...) ((frame_buf_config_t){ \
    FRAME_BUF_CONFIG_DEFAULTS, \
    __VA_ARGS__ \
})

typedef enum {
    FRAME_BUF_INIT_TYPE_NONE = 0,
    FRAME_BUF_INIT_TYPE_INST,
    FRAME_BUF_INIT_TYPE_BUF,
    FRAME_BUF_INIT_TYPE_MEMBLOCK,
    FRAME_BUF_INIT_TYPE_ALLOC,
} frame_buf_init_type_t;

typedef struct {
    frame_buf_init_type_t type;
    frame_buf_config_t *config;
    union {
        frame_buf_t *inst;
        ibuf_t *buf;
        memblock_t memblock;
        bool alloc;
    } init_args;
} frame_buf_init_args_t;
#define FRAME_BUF_INIT_ARGS_NONE ((frame_buf_init_args_t){ .type = FRAME_BUF_INIT_TYPE_NONE, .config = NULL, .init_args = {0} })



code_t frame_buf_from_display(frame_buf_t *self, struct __display *display, frame_buf_config_t *config);
code_t frame_buf_init(frame_buf_t *self, display_dim_t width, display_dim_t height, color_mode_t color_mode, frame_buf_config_t *config);
void frame_buf_set_rotation(frame_buf_t *self, drawing_surface_rotation_t rotation);
code_t frame_buf_write_to_display(frame_buf_t *self, struct __display *display);
code_t frame_buf_set_active_buffers(frame_buf_t *self, void *write_buffer, void *read_buffer);
bool frame_buf_is_locked(frame_buf_t *self);
// can be called to manually update the state of the frame buffer if events/irq are not used
code_t frame_buf_update(frame_buf_t *self);
float frame_buf_get_write_progress(frame_buf_t *self);
// #if OS_CAPS_AND(IO_DMA, IO_IRQ)
// code_t frame_buf_create_dma(frame_buf_t *self, bool auto_update);
// void frame_buf_set_dma(frame_buf_t *self, dma_channel_t *dma, bool auto_update);
// #endif

#endif