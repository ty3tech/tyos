#pragma once


#include "t3/ic/displays/core.h"
#include "t3/ic/displays/display_bus.h"
#include "t3/core/bin.h"
#include "t3/io/dma.h"
#include "t3/core/time.h"
#include "t3/gui/color.h"


#if OS_CAPS(IC_DISPLAYS_FRAME_BUF)


#define FRAME_BUF_DEFAULT_ADDRESSING_MODE DISPLAY_ADDRESSING_MODE_HORIZONTAL


typedef struct __frame_buf {
    bin_writer_t writer;
    bin_reader_t reader;
    ibuf_t *buffers[CFG_IC_DISPLAYS_FRAME_BUF_MAX_BUFFERS];
    ibuf_t *write_buffer;
    ibuf_t *read_buffer;
    len_t buffer_offset;
    drawing_surface_t surface;
    struct __display *display;
    int16_t bytes_per_px;
    display_dim_t width;
    display_dim_t height;
    drawing_surface_rotation_t rotation;
    display_addressing_mode_t addressing_mode;
    bool is_locked[2];
    // is_write_pending indicates that when the frame buffer is unlocked, it should immediately
    // begin another write to the display
    bool is_writing;
    bool is_write_pending;
#if OS_CAPS(CORE_EVENTS)
    event_t write_complete;
    // a frame that was being sent was stopped before it finished (the DMA transfer was
    // aborted). the frame is lost and write_complete is NOT emitted for it.
    event_t write_aborted;
    event_t rotation_changed;
    event_t buffer_swapped;
#endif
#if OS_CAPS_AND(IO_DMA, IO_IRQ)
    dma_channel_t *dma;
    timed_func_t *auto_update_func;
    bool auto_update_dma;
#endif
} frame_buf_t;

#if OS_CAPS(IO_DMA)
typedef struct {
    bool use_dma;
    bool auto_update_dma;
    bool reinit;
    timed_func_t *auto_update_func;
    dma_channel_t *dma;
    dma_periph_type_t dest_type;
    void *dest;
} framebuf_dma_config_t;
#define FRAMEBUF_DMA_CONFIG_DEFAULTS \
    .use_dma = false, \
    .auto_update_dma = false, \
    .reinit = false, \
    .auto_update_func = NULL, \
    .dma = NULL, \
    .dest_type = DMA_PERIPH_NONE, \
    .dest = NULL
#define FRAMEBUF_DMA_CONFIG(...) CONFIG(framebuf_dma_config_t, FRAMEBUF_DMA_CONFIG_DEFAULTS OPT_VARGS(__VA_ARGS__))
#endif

typedef struct __frame_buf_config {
    ibuf_t *buffers[CFG_IC_DISPLAYS_FRAME_BUF_MAX_BUFFERS];
    size_t buffer_offset;
    // TODO: buffer_count instead? allow more than 2?
    bool double_buffer;
    drawing_surface_rotation_t rotation;
    display_addressing_mode_t addressing_mode;
    struct __display *display;
#if OS_CAPS(IO_DMA)
    framebuf_dma_config_t dma_config;
#endif
} frame_buf_config_t;
#if OS_CAPS(IO_DMA)
#define FRAME_BUF_CONFIG_DEFAULTS \
    .buffers = {NULL, NULL}, \
    .buffer_offset = 0, \
    .double_buffer = false, \
    .rotation = DRAWING_SURFACE_ROTATION_0, \
    .addressing_mode = DISPLAY_ADDRESSING_MODE_DEFAULT, \
    .display = NULL, \
    .dma_config = FRAMEBUF_DMA_CONFIG()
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
    frame_buf_config_t config;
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
code_t frame_buf_config_dma(frame_buf_t *self, framebuf_dma_config_t *dma_config);
code_t frame_buf_dma_reinit(frame_buf_t *self);
code_t frame_buf_set_dma_target(frame_buf_t *self, dma_periph_type_t dest_type, void *dest);
void frame_buf_set_rotation(frame_buf_t *self, drawing_surface_rotation_t rotation);
code_t frame_buf_write_to_display(frame_buf_t *self, struct __display *display);
code_t frame_buf_write_to_surface(frame_buf_t *self, drawing_surface_t *surface);
code_t frame_buf_write_to_dbus(frame_buf_t *self, display_bus_t *dbus);
// convenience function that will write to the associated display if it exists, otherwise returns an error
code_t frame_buf_write(frame_buf_t *self);
code_t frame_buf_set_active_buffers(frame_buf_t *self, void *write_buffer, void *read_buffer);
bool frame_buf_is_locked(frame_buf_t *self);
uint8_t frame_buf_buffer_count(frame_buf_t *self);
// can be called to manually update the state of the frame buffer if events/irq are not used
code_t frame_buf_update(frame_buf_t *self);
float frame_buf_get_write_progress(frame_buf_t *self);
code_t frame_buf_await(frame_buf_t *self, ticks_t timeout);
// #if OS_CAPS_AND(IO_DMA, IO_IRQ)
// code_t frame_buf_create_dma(frame_buf_t *self, bool auto_update);
// void frame_buf_set_dma(frame_buf_t *self, dma_channel_t *dma, bool auto_update);
// #endif

#endif