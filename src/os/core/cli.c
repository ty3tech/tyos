#include "t3/cli.h"
#include "t3/str.h"
#include "t3/core/events.h"
#include "t3/core/time.h"
#include "t3/core/stream.h"
#include "t3/containers/pool.h"
#include "t3/containers/arraylist.h"
#include "t3/math.h"
#include "t3/text.h"


#if OS_CAPS(CORE_CLI)

#if OS_CAPS(CORE_MARKDOWN)
#include "t3/lib/nanoprintf.h"
#endif

#define __CLI_MIN_WIDTH 32

static pool_t __cli_msg_pool;
static pool_t __cli_cmd_pool;
static hashtable_t __cli_cmd_reg;


static const char __heading_exclam[] = "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!";
static const char __heading_up[] = "^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^";
static const char __heading_eq[] = "=========================================================";
static const char __heading_dash[] = "---------------------------------------------------------";

cli_heading_t cli_heading1 = {
    .open = __heading_exclam,
    .close = __heading_up,
    .walls = "!!!",
    .newline_before = true,
    .newline_after = false
};

cli_heading_t cli_heading2 = {
    .open = __heading_eq,
    .close = __heading_eq,
    .walls = "||",
    .newline_before = false,
    .newline_after = false
};

cli_heading_t cli_heading3 = {
    .open = __heading_dash,
    .close = __heading_dash,
    .walls = "|",
    .newline_before = true,
    .newline_after = true
};


#if OS_CAPS(CORE_ANSI)

/******** ANSI_LOG *********/
static pool_t __ansi_style_pool;

void ansi_style_init(ansi_style_t *style) {
    style->mode = ANSI_STYLE_NONE;
    style->fg_color = ANSI_FG_DEFAULT;
    style->bg_color = ANSI_BG_DEFAULT;
    style->buf[0] = '\0';
}

ansi_style_t *ansi_style_take() {
    // TODO: configurable pool? alloc here if pooling disabled?
    if (__ansi_style_pool.base.capacity == 0) {
        pool_init(&__ansi_style_pool, &POOL_CONFIG(.item_type = {DATATYPE_OBJECT, sizeof(ansi_style_t)}, .init_capacity = 4));
    }
    return pool_take(&__ansi_style_pool);
}

void ansi_style_reset(ansi_style_t *style) {
    style->mode = ANSI_STYLE_NONE;
    style->fg_color = ANSI_FG_DEFAULT;
    style->bg_color = ANSI_BG_DEFAULT;
    style->buf[0] = '\0';
}

void ansi_style_set(ansi_style_t *style, const char *mode, const char *fg_color, const char *bg_color) {
    if (mode == NULL) {
        style->mode = ANSI_STYLE_NONE;
    } else {
        style->mode = mode;
    }

    if (fg_color == NULL) {
        style->fg_color = ANSI_FG_DEFAULT;
    } else {
        style->fg_color = fg_color;
    }

    if (bg_color == NULL) {
        style->bg_color = ANSI_BG_DEFAULT;
    } else {
        style->bg_color = bg_color;
    }

    // TODO: can we get rid of buffer and write directly to stream?
    char *end = style->buf + sizeof(style->buf);
    // TODO: necessary to reset graphics first?
    // char *p = mem->ccpy(style->buf, ANSI_GRAPHICS_BEGIN ANSI_RESET ANSI_GRAPHICS_END, 0, sizeof(style->buf) - 1);
    char *p = style->buf;
    if (style->mode != NULL || style->fg_color != NULL || style->bg_color != NULL) {
        p = MEMCCPY(p, ANSI_GRAPHICS_BEGIN, 0, end - p);
    
        if (style->mode != NULL) {
            p = mem->ccpy(p - 1, style->mode, 0, end - p);
            p = mem->ccpy(p - 1, ANSI_SEP, 0, end - p);
        }
        if (style->fg_color != NULL) {
            p = mem->ccpy(p - 1, style->fg_color, 0, end - p);
            p = mem->ccpy(p - 1, ANSI_SEP, 0, end - p);
        }
        if (style->bg_color != NULL) {
            p = mem->ccpy(p - 1, style->bg_color, 0, end - p);
            p = mem->ccpy(p - 1, ANSI_SEP, 0, end - p);
        }
        // p - 2 to remove the last separator
        p = mem->ccpy(p - 2, ANSI_GRAPHICS_END, 0, end - p);
    } else {
        // shouldn't ever reach here, at least one of the fields must be set
        // defaults should ensure that all fields are actually set
        p[0] = '\0';
    }
}

#define __ANSI_STYLE_REVERT_BUF_SIZE 16

code_t ansi_style_create_revert(ansi_style_t *style, char revert_buf[__ANSI_STYLE_REVERT_BUF_SIZE]) {
    validate_not_null(style, revert_buf);

    if (style->mode != NULL) {
        uint8_t mode_len = strnlen(style->mode, sizeof(style->buf));

        if (mode_len < 1 || style->mode[0] == '\0') {
            warn("ansi_style_create_revert: style mode is NULL, no revert can be created");
            revert_buf[0] = '\0';
            return CODE_NO_CHANGE;
        }
        
        char *end = revert_buf + __ANSI_STYLE_REVERT_BUF_SIZE;
        mem->ccpy(revert_buf, ANSI_GRAPHICS_BEGIN, 0, __ANSI_STYLE_REVERT_BUF_SIZE - 1);
        uint8_t p = sizeof(ANSI_GRAPHICS_BEGIN) - 1;

        // TODO: can we get rid of buffer and write directly to stream?
        for (int i = p; i < mode_len; i++) {
            if (style->mode[i] == '\0') {
                break;
            }
            if (style->mode[i] == ';') {
                // echo separators
                revert_buf[p++] = ';';
                // p = mem->ccpy(p - 1, ';', 0, end - p);
            } else if (style->mode[i] == '0') {
                // no special revert needed for reset
                revert_buf[p++] = '0';
                // p = mem->ccpy(p - 1, '\0', 0, end - p);
            } else {
                revert_buf[p++] = '2';
                // p = mem->ccpy(p - 1, '2', 0, end - p);

                if (style->mode[i] == '1') {
                    // bold is reset with 22m
                    revert_buf[p++] = '2';
                    // p = mem->ccpy(p - 1, '2', 0, end - p);
                } else {
                    // everything else is reset with 2?m where ? is the mode char
                    // i.e. italic (3m) is reset with 23m, etc.
                    revert_buf[p++] = style->mode[i];
                    // p = mem->ccpy(p - 1, style->mode[i], 0, end - p);
                }
            }
        }
        revert_buf[p++] = (ANSI_GRAPHICS_END)[0];
        revert_buf[p] = '\0';
    } else {
        warn("ansi_style_create_revert: style mode is NULL, no revert can be created");
        revert_buf[0] = '\0';
        return CODE_NO_CHANGE;
    }

    return CODE_SUCCESS;
}

// TODO: these revert functions share a lot of code (mode revert), find a way 
// to extract that to a common function, or make one callable by the other
// without extra overhead
char *ansi_style_revert(ansi_style_t *style, ansi_style_t *revert_to) {
    char revert_buf[16];

    if (style->mode != NULL) {
        if_not_try(ansi_style_create_revert(style, revert_buf)) {
            return NULL; // if creating revert fails, return NULL
        }

        uint8_t mode_len = strnlen(style->mode, sizeof(style->buf));

        if (mode_len < 1 || style->mode[0] == '\0') {
            return NULL;
        }
        
        // char *end = revert_buf + sizeof(revert_buf);
        // mem->ccpy(revert_buf, ANSI_GRAPHICS_BEGIN, 0, sizeof(revert_buf) - 1);
        // uint8_t p = sizeof(ANSI_GRAPHICS_BEGIN) - 1;

        // // TODO: can we get rid of buffer and write directly to stream?
        // for (int i = p; i < mode_len; i++) {
        //     if (style->mode[i] == '\0') {
        //         break;
        //     }
        //     if (style->mode[i] == ';') {
        //         // echo separators
        //         revert_buf[p++] = ';';
        //         // p = mem->ccpy(p - 1, ';', 0, end - p);
        //     } else if (style->mode[i] == '0') {
        //         // no special revert needed for reset
        //         revert_buf[p++] = '0';
        //         // p = mem->ccpy(p - 1, '\0', 0, end - p);
        //     } else {
        //         revert_buf[p++] = '2';
        //         // p = mem->ccpy(p - 1, '2', 0, end - p);

        //         if (style->mode[i] == '1') {
        //             // bold is reset with 22m
        //             revert_buf[p++] = '2';
        //             // p = mem->ccpy(p - 1, '2', 0, end - p);
        //         } else {
        //             // everything else is reset with 2?m where ? is the mode char
        //             // i.e. italic (3m) is reset with 23m, etc.
        //             revert_buf[p++] = style->mode[i];
        //             // p = mem->ccpy(p - 1, style->mode[i], 0, end - p);
        //         }
        //     }
        // }
        // revert_buf[p++] = (ANSI_GRAPHICS_END)[0];
        // revert_buf[p] = '\0';
        // // p = mem->ccpy(p - 1, ANSI_GRAPHICS_END, 0, end - p);

        mem->ccpy(style->buf, revert_buf, 0, sizeof(style->buf));
        style->mode = revert_buf;
    } else if (revert_to != NULL) {
        mem->ccpy(revert_buf, revert_to->mode, 0, sizeof(revert_buf));
    } else {
        return NULL;
    }

    if (revert_to != NULL) {
        ansi_style_set(style, revert_buf, revert_to->fg_color, revert_to->bg_color);
    } else {
        ansi_style_set(style, revert_buf, NULL, NULL);
    }

    return style->buf;
}

char *ansi_style_revert_mode(ansi_style_t *style) {
    if (style->mode == NULL) {
        return NULL;
    }

    uint8_t mode_len = strnlen(style->mode, sizeof(style->buf));

    if (mode_len < 1 || style->mode[0] == '\0') {
        return NULL;
    }
    
    char revert_buf[16];
    char *end = revert_buf + sizeof(revert_buf);
    mem->ccpy(revert_buf, ANSI_GRAPHICS_BEGIN, 0, sizeof(revert_buf) - 1);
    uint8_t p = sizeof(ANSI_GRAPHICS_BEGIN) - 1;

    // TODO: can we get rid of buffer and write directly to stream?
    for (int i = p; i < mode_len; i++) {
        if (style->mode[i] == '\0') {
            break;
        }
        if (style->mode[i] == ';') {
            // echo separators
            revert_buf[p++] = ';';
            // p = mem->ccpy(p - 1, ';', 0, end - p);
        } else if (style->mode[i] == '0') {
            // no special revert needed for reset
            revert_buf[p++] = '0';
            // p = mem->ccpy(p - 1, '\0', 0, end - p);
        } else {
            revert_buf[p++] = '2';
            // p = mem->ccpy(p - 1, '2', 0, end - p);

            if (style->mode[i] == '1') {
                // bold is reset with 22m
                revert_buf[p++] = '2';
                // p = mem->ccpy(p - 1, '2', 0, end - p);
            } else {
                // everything else is reset with 2?m where ? is the mode char
                // i.e. italic (3m) is reset with 23m, etc.
                revert_buf[p++] = style->mode[i];
                // p = mem->ccpy(p - 1, style->mode[i], 0, end - p);
            }
        }
    }
    revert_buf[p++] = (ANSI_GRAPHICS_END)[0];
    revert_buf[p] = '\0';
    // p = mem->ccpy(p - 1, ANSI_GRAPHICS_END, 0, end - p);
    mem->ccpy(style->buf, revert_buf, 0, sizeof(style->buf));
    style->mode = style->buf;
    return style->buf;
}

void ansi_style_dispose(ansi_style_t *style) {
    ansi_style_reset(style);
    pool_return(&__ansi_style_pool, style);
}

code_t ansi_log_init(ansi_log_t *self, cli_writer_t *cli, bool auto_newline, bool auto_flush) {
    if (cli == NULL || cli->stream == NULL || 
        !cli->stream->can_seek(cli->stream, STREAM_CHANNEL_WRITE) || 
        !cli->stream->can_write(cli->stream)) {
        return error(CODE_INVALID_PARAM, "ansi_log_init: cli is null or stream is not seekable or not writable");
    }
    self->cli = cli;
    self->stream = cli->stream;
    self->auto_flush = auto_flush;
    self->auto_newline = auto_newline;
    stack_config_t args = STACK_CONFIG();
    debug_name_set(&args, "style_stack");
    args.init_capacity = 4;
    try_fail(stack_init(&self->style_stack, &args));
    ansi_log_reset(self);
    return CODE_SUCCESS;
}

void ansi_log_reset(ansi_log_t *self) {
    self->stream->seek(self->stream, STREAM_CHANNEL_ANY, 0, NULL);
    ansi_style_set(&self->def_style, NULL, NULL, NULL);
}

code_t ansi_log_style_begin(ansi_log_t *self, const char *mode, const char *fg_color, const char *bg_color) {
    ansi_style_t *style = pool_take(&__ansi_style_pool);
    ansi_style_set(style, mode, fg_color, bg_color);
    try_fail(stack_push(&self->style_stack, style));
    
    return stream_write_strln(self->stream, style->buf, strlen(style->buf), sizeof(style->buf), false);
}

code_t ansi_log_style_end(ansi_log_t *self) {
    ansi_style_t *style = NULL;

    if (self->style_stack.count > 0) {
        style = stack_pop(&self->style_stack);

        if (style != NULL) {
            // revert any modes that were set by the prev style
            ansi_style_revert_mode(style);
            // self->stream->write(self->stream, style->buf, strnlen(style->buf, sizeof(style->buf)));
            try_fail(stream_write_strln(self->stream, style->buf, strlen(style->buf), sizeof(style->buf), false));

            ansi_style_reset(style);
            pool_return(&__ansi_style_pool, style);

            // if there is another style on the stack, use it
            style = stack_peek(&self->style_stack);
        }
    } else {
        warn("ansi_log_style_end: style_stack is empty");
    }

    if (style == NULL) {
        // if there is no style left on the stack use the default style
        style = &self->def_style;
    }
    try_fail(stream_write_strln(self->stream, style->buf, strlen(style->buf), sizeof(style->buf), false));

    if (self->auto_flush) {
        try_fail(ansi_log_flush(self, self->auto_newline));
    }
    return CODE_SUCCESS;
}

code_t ansi_log_style_print(ansi_log_t *self, char *text, const char *mode, const char *fg_color, const char *bg_color, ...) {
    va_list valist;
    va_start(valist, bg_color);
    code_t result = ansi_log_style_printv(self, text, mode, fg_color, bg_color, valist);
    va_end(valist);
    return result;
}

code_t ansi_log_style_printv(ansi_log_t *self, char *text, const char *mode, const char *fg_color, const char *bg_color, va_list valist) {
    ansi_style_t style;
    //create a temp style to write the text
    ansi_style_set(&style, mode, fg_color, bg_color);
    try_fail(stream_write_strn(self->stream, style.buf, sizeof(style.buf), false));
    // write the text itself
    if (VALIST_IS_EMPTY(valist)) {
        try_fail(stream_write_str(self->stream, text, false));
    } else {
        try_fail(stream_write_strv(self->stream, false, text, valist));
    }
    // revert the temp style
    ansi_style_revert_mode(&style);
    try_fail(stream_write_strn(self->stream, style.buf, sizeof(style.buf), false));

    // return to the previous style
    ansi_style_t *rev_style = stack_peek(&self->style_stack);
    if (rev_style == NULL) {
        rev_style = &self->def_style;
    }

    try_fail(stream_write_strn(self->stream, rev_style->buf, sizeof(rev_style->buf), false));

    if (self->auto_flush) {
        try_fail(ansi_log_flush(self, self->auto_newline));
    }       
    return CODE_SUCCESS;
}

code_t ansi_log_print(ansi_log_t *self, char *text) {
    return ansi_log_printv(self, text, valist_empty);
}

code_t ansi_log_printf(ansi_log_t *self, char *text, ...) {
    va_list valist;
    va_start(valist, text);
    code_t result = ansi_log_printv(self, text, valist);
    va_end(valist);
    return result;
}

code_t ansi_log_printv(ansi_log_t *self, char *text, va_list valist) {
    if (VALIST_IS_EMPTY(valist)) {
        return stream_write_str(self->stream, text, false);
    } else {
        return stream_write_strv(self->stream, false, text, valist);
    }
}

code_t ansi_log_flush(ansi_log_t *self, bool add_newline) {
    if (self->stream->can_flush(self->stream)) {
        if (add_newline) {
            try_fail(stream_write_str(self->stream, "\n", true));
        } else {
            try_fail(stream_write_str(self->stream, "", true));
        }
        
        return self->stream->flush(self->stream);
    }

    return CODE_UNHANDLED;
}

void ansi_log_dispose(ansi_log_t *self) {
    if (self == NULL) return;

    // ansi_log should not be the owner of the stream, so don't dispose it here...
    if (self->stream != NULL && self->stream->owner == self) {
        stream_dispose(self->stream);
    }
    self->stream = NULL;

    stack_dispose(&self->style_stack);
    self->cli = NULL;
}

#endif


#if OS_CAPS(CORE_MARKDOWN)

/********* MARKDOWN *********/
const char *__markdown_escape_chars = "\\`~*_{}[]()<>/#+-.!|%";

void md_writer_init(md_writer_t *md, ansi_log_t *ansi, bool auto_newline, bool auto_flush) {
    md->ansi = ansi;
    md->auto_newline = auto_newline;
    md->auto_flush = auto_flush;
    md->heading_styles[0] = &cli_heading1;
    md->heading_styles[1] = &cli_heading2;
    md->heading_styles[2] = &cli_heading3;
}

void md_write(md_writer_t *md, char *format, ...) {
    va_list valist;
    va_start(valist, format);
    md_writev(md, format, valist);
    va_end(valist);
}

void md_writev(md_writer_t *md, char *format, va_list valist) {
    len_t max = 0;
    ansi_log_t *ansi = md->ansi;
    stream_t *stream = ansi->stream;

    if (stream->can_seek(stream, STREAM_CHANNEL_WRITE)) {
        max = stream->get_size(stream, STREAM_CHANNEL_WRITE);
    } else {
        // TODO: what max here? can we chunk this so it doesn't matter?
        max = 1024;
    }

    len_t n = 0;

    const char *p = format;
    char in = '\0';
    char out = '\0';
    bool escape_next = false;
    uint8_t hlvl_open = 0;
    uint8_t hlvl_close = 0;
    const char *heading_start = NULL;
    uint8_t slvl_open = 0;
    uint8_t slvl_close = 0;
    const char *style_start = NULL;
    uint8_t stlvl_open = 0;
    uint8_t stlvl_close = 0;
    const char *strike_start = NULL;
    uint8_t clvl_open = 0;
    uint8_t clvl_close = 0;
    const char *code_start = NULL;
    uint8_t bqlvl = 0;
    const char *open_tag_start = NULL;
    const char *open_tag_end = NULL;
    const char *close_tag_start = NULL;
    const char *close_tag_end = NULL;
    bool tag_terminated = false;
    const char *link_text_start = NULL;
    const char *link_text_end = NULL;
    const char *link_url_start = NULL;
    const char *link_url_end = NULL;
    const char *content_start = NULL;
    bool end_of_msg = false;

    // TODO: npf functions/types are no longer exposed through stream.h, they were
    // awkwardly placed there and if npf is to be included elsewhere, "stream" shouldn't be the
    // source of truth for it... need to either abstract the npf_begin_stream function, 
    // or provide proper headers for npf, rather than relying on stream.h.
    npf_bufputc_ctx_t bufputc_ctx;
    npf_cnt_putc_ctx_t cntputc_ctx;

    npf_begin_stream(&bufputc_ctx, &cntputc_ctx, stream, max);

    while (!end_of_msg) {
        if (p == NULL || *p == '\0' || n >= max) {
            // end of string, flush any remaining styles
            // run the loop one more time to close out and flush any remaining styles
            // that end at the end of the string, but be sure not to try to read past
            // the end of the string
            end_of_msg = true;
            in = '\0';
        } else {
            in = *p;
        }

        if (escape_next) {
            char *esc_char = memchr(__markdown_escape_chars, in, strlen(__markdown_escape_chars));

            if (esc_char == NULL) {
                // TODO: error here? or just ignore? or print a literal?
                out = '\\';
            } else {
                out = *esc_char;
            }
        } else {

            // STYLE BLOCK (ITALIC, BOLD, BOLD+ITALIC)
            if (in == '*') {
                if (slvl_open > 0 && content_start != NULL) {
                    slvl_close++;
                } else {
                    slvl_open++;
                    if (style_start == NULL) {
                        style_start = p;
                    }
                }
            } else if (slvl_close > 0) {
                if (slvl_close != slvl_open) {
                    // syntax error... use slvl_open?
                    slvl_close = slvl_open;
                }
                if (content_start == NULL) {
                    // error... somehow missed the content start?
                    content_start = style_start + slvl_open;
                }

                const char *content_end = p - slvl_close;
                len_t content_len = content_end - content_start;
                if (content_len > 0) {
                    char content_buf[content_len + 1];
                    mem->ccpy(content_buf, content_start, 0, content_len);
                    content_buf[content_len] = '\0';

                    if (slvl_open == 1) {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_ITALIC, NULL, NULL);
                    } else if (slvl_open == 2) {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD, NULL, NULL);
                    } else {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_ITALIC, NULL, NULL);
                    }
                }
                style_start = NULL;
                content_start = NULL;
                slvl_open = 0;
                slvl_close = 0;
            } else if (slvl_open > 0) {
                if (content_start == NULL) {
                    content_start = p;
                }
            }

            // HEADLINE BLOCK (H1, H2, H3)
            if (in == '#') {
                if (hlvl_open > 0 && content_start != NULL) {
                    hlvl_close++;
                } else {
                    hlvl_open++;
                    if (heading_start == NULL) {
                        heading_start = p;
                    }
                }
            } else if (hlvl_close > 0) {
                if (hlvl_close != hlvl_open) {
                    // syntax error... use hlvl_open?
                    hlvl_close = hlvl_open;
                }
                if (content_start == NULL) {
                    // error... somehow missed the content start?
                    content_start = heading_start + hlvl_open;
                }

                const char *content_end = p - hlvl_close;
                len_t content_len = content_end - content_start;
                if (content_len > 0) {
                    char content_buf[content_len + 1];
                    mem->ccpy(content_buf, content_start, 0, content_len);
                    content_buf[content_len] = '\0';

                    // TODO: heading styles? bold/underline text with special fg/bg colors
                    // and prefix/suffix chars to make them stand out? maybe line breaks
                    // before and/or after?

                    // TODO: allow more than 3 heading levels?
                    if (hlvl_open > 3) {
                        hlvl_open = 3;
                    }
                    
                    cli_heading(md->ansi->cli, md->heading_styles[hlvl_open - 1], false, content_buf, valist);
                }
                heading_start = NULL;
                content_start = NULL;
                hlvl_open = 0;
                hlvl_close = 0;
            } else if (hlvl_open > 0) {
                if (content_start == NULL) {
                    content_start = p;
                }
            }

            // STRIKETHROUGH BLOCK (strike, underline, double underline)
            if (in == '~') {
                if (stlvl_open > 0 && content_start != NULL) {
                    stlvl_close++;
                } else {
                    stlvl_open++;
                    if (strike_start == NULL) {
                        strike_start = p;
                    }
                }
            } else if (stlvl_close > 0) {
                if (stlvl_close != stlvl_open) {
                    // syntax error... use stlvl_open?
                    stlvl_close = stlvl_open;
                }
                if (content_start == NULL) {
                    // error... somehow missed the content start?
                    content_start = strike_start + stlvl_open;
                }

                const char *content_end = p - stlvl_close;
                len_t content_len = content_end - content_start;
                if (content_len > 0) {
                    char content_buf[content_len + 1];
                    mem->ccpy(content_buf, content_start, 0, content_len);
                    content_buf[content_len] = '\0';

                    // TODO: use this syntax for underline/strikethrough?
                    if (stlvl_open == 1) {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
                    } else if (stlvl_open == 2) {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_STRIKE, NULL, NULL);
                    } else {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_DOUBLE_UNDERLINE, NULL, NULL);
                    }
                }
                strike_start = NULL;
                content_start = NULL;
                stlvl_open = 0;
                stlvl_close = 0;
            } else if (stlvl_open > 0) {
                if (content_start == NULL) {
                    content_start = p;
                }
            }

            // CODE BLOCK
            if (in == '`') {
                if (clvl_open > 0 && content_start != NULL) {
                    clvl_close++;
                } else {
                    clvl_open++;
                    if (code_start == NULL) {
                        code_start = p;
                    }
                }
            } else if (clvl_close > 0) {
                if (clvl_close != clvl_open) {
                    // syntax error... use clvl_open?
                    clvl_close = clvl_open;
                }
                if (content_start == NULL) {
                    // error... somehow missed the content start?
                    content_start = code_start + clvl_open;
                }

                const char *content_end = p - clvl_close;
                len_t content_len = content_end - content_start;
                if (content_len > 0) {
                    char content_buf[content_len + 1];
                    mem->ccpy(content_buf, content_start, 0, content_len);
                    content_buf[content_len] = '\0';

                    char *bp = content_buf;
                    len_t style_stack_start = ansi->style_stack.count;
                    uint16_t max_width = 0;
                    uint16_t cur_width = 0;

                    // measure the longest line to align all rows into a block
                    while (*bp != '\0') {
                        if (*bp == '\n') {
                            if (cur_width > max_width) {
                                max_width = cur_width;
                            }
                            cur_width = 0;
                        } else {
                            cur_width++;
                        }
                        bp++;
                    }
                    if (cur_width > max_width) {
                        max_width = cur_width;
                    }

                    cur_width = 0;
                    bp = content_buf;

                    while (bp != NULL) {
                        if (bp == content_buf || *bp == '\n' || *bp == '\0') {
                            if (bp != content_buf && ansi->style_stack.count > style_stack_start) {
                                // as long as we're not at the beginning of the buffer
                                // and there is a style on the stack, pad the end then end the style
                                // from the previous code block
                                for (int i = 0; i < (max_width - cur_width) + 1; i++) {
                                    // pad the ending to form a block
                                    ansi_log_putc(ansi, ' ');
                                }
                                cur_width = 0;
                                ansi_log_style_end(ansi);
                            }
                            
                            cli_newline(md->ansi->cli, false);

                            if (*bp == '\0') {
                                break;
                            }
                            
                            cli_write(md->ansi->cli, false, false, "  ");
                            ansi_log_style_print(ansi, "  ", ANSI_STYLE_NONE, ANSI_FG_DEFAULT, ANSI_BG_256(237));
                            ansi_log_style_begin(ansi, ANSI_STYLE_NONE, ANSI_BG_256(232), ANSI_BG_256(248));
                            ansi_log_putc(ansi, ' ');

                            if (bp == content_buf) {
                                // don't forget the first character
                                ansi_log_putc(ansi, *bp);
                                cur_width++;
                            }
                        } else {
                            ansi_log_putc(ansi, *bp);
                            cur_width++;
                        }
                        bp++;
                    }
                    
                    // ansi_log_putc(ansi, ' ');

                    if (ansi->style_stack.count > style_stack_start) {
                        ansi_log_style_end(ansi);
                    }
                    // cli_newline(md->ansi->cli, false);
                }
                code_start = NULL;
                content_start = NULL;
                clvl_open = 0;
                clvl_close = 0;
            } else if (clvl_open > 0) {
                if (content_start == NULL) {
                    content_start = p;
                }
            }

            // LINK TEXT
            if (in == '[') {
                if (link_text_start != NULL) {
                    // TODO: does [[ anything ]] mean anything?
                    link_text_start = p;
                } else {
                    link_text_start = p;
                }
            } else if (in == ']') {
                if (link_text_start != NULL) {
                    // TODO: link text... use for underline?
                    link_text_end = p;
                } else {
                    // TODO: error here? or just ignore? or print a literal?
                    out = in;
                }
            } else if (link_text_end != NULL) {
                if (content_start == NULL) {
                    // error... somehow missed the content start?
                    content_start = link_text_start + 1;
                }

                const char *content_end = link_text_end;
                len_t content_len = content_end - content_start;
                
                if (content_len > 0) {
                    char content_buf[content_len + 1];
                    mem->ccpy(content_buf, content_start, 0, content_len);
                    content_buf[content_len] = '\0';
                    ansi_log_style_print(ansi, content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
                }

                link_text_start = NULL;
                link_text_end = NULL;
                content_start = NULL;
            } else if (link_text_start != NULL) {
                if (content_start == NULL) {
                    content_start = p;
                }
            }

            // LINK URL
            if (in == '(') {
                if (link_url_start != NULL) {
                    // TODO: does [[ anything ]] mean anything?
                    link_url_start = p;
                } else {
                    // TODO: error here? or just ignore? or print a literal?
                    out = in;
                }
            } else if (in == ')') {
                if (link_url_start != NULL) {
                    // TODO: link text... use for underline?
                    link_url_end = p;
                } else {
                    // TODO: error here? or just ignore? or print a literal?
                    out = in;
                }
            } else if (link_url_end != NULL) {
                if (content_start == NULL) {
                    // error... somehow missed the content start?
                    content_start = link_url_start + 1;
                }

                const char *content_end = link_url_end;
                len_t content_len = content_end - content_start;
                
                if (content_len > 0) {
                    char content_buf[content_len + 1];
                    mem->ccpy(content_buf, content_start, 0, content_len);
                    content_buf[content_len] = '\0';
                    ansi_log_style_print(ansi, content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
                }

                link_url_start = NULL;
                link_url_end = NULL;
                content_start = NULL;
            } else if (link_url_start != NULL) {
                if (content_start == NULL) {
                    content_start = p;
                }
            }

            // HTML TAGS
            if (in == '/') {
                if (close_tag_start != NULL) {
                    if (close_tag_start == p - 1) {
                        // tag is properly closed
                        tag_terminated = true;
                    } else {
                        // tag is not properly closed
                    }
                } else {
                    // TODO: error here? or just ignore? or print a literal?
                    out = in;
                }
            } else if (in == '<') {
                if (open_tag_start == NULL) {
                    open_tag_start = p;
                } else {
                    close_tag_start = p;
                }
            } else if (in == '>') {
                if (close_tag_start != NULL) {
                    // close of end tag, can now process the tag
                    close_tag_end = p;

                    char open_tag[(open_tag_start + 1) - (open_tag_end - 1)];
                    mem->ccpy(open_tag, open_tag_start, 0, open_tag_start - open_tag_end);
                    char close_tag[(close_tag_start + tag_terminated + 1) - (close_tag_end - 1)];
                    mem->ccpy(close_tag, close_tag_start, 0, close_tag_start - close_tag_end);
                    uint8_t tag_len = strnlen(open_tag, sizeof(open_tag));

                    if (strncmp(open_tag, close_tag, sizeof(open_tag)) == 0) {
                        // open/close tags agree, process tag contents
                        len_t tag_content_len = close_tag_start - open_tag_end;
                        if (tag_content_len > 0) {
                            char tag_content_buf[tag_content_len];
                            mem->ccpy(tag_content_buf, open_tag_end, 0, tag_content_len);

                            if (strncmp(open_tag, "code", tag_len) == 0) {
                                // TODO: code blocks?
                            } else if (strncmp(open_tag, "b", tag_len) == 0) {
                                ansi_log_style_print(ansi, tag_content_buf, ANSI_STYLE_BOLD, NULL, NULL);
                            } else if (strncmp(open_tag, "u", tag_len) == 0) {
                                ansi_log_style_print(ansi, tag_content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
                            } else {
                                // TODO: error here? or just ignore? or print a literal?
                                try(stream->write(stream, tag_content_buf, tag_content_len));
                            }
                        } else {
                            // empty tag, ignore? warn?
                        }
                    } else {
                        // open/close tags do not agree, error, or multi-tag support?...
                    }

                    open_tag_start = NULL;
                    open_tag_end = NULL;
                    close_tag_start = NULL;
                    close_tag_end = NULL;
                    tag_terminated = false;
                } else if (open_tag_start != NULL) {
                    open_tag_end = p;
                } else {
                    // TODO: blockquote??
                    // TODO: error here? or just ignore? or print a literal?
                    bqlvl++;
                    out = in;
                }
            }

            // ESCAPE CHAR
            if (in == '\\') {
                if (escape_next) {
                    out = '\\';
                } else {
                    escape_next = true;
                }
            
            // FORMAT CHAR
            } else if (in == '%') {
                // TODO: npf_format_cnt was a custom function based on the nanoprintf npf_format function  
                // (now npf_vpprintf?) it handled just the extraction for the next variable argument 
                // and returned the end pointer of the format specifier. since updating npf, this code was 
                // overwritten and needs to be brought back, or an alternative approach should be used 
                // to handle format specifiers correctly.
                const char *end = npf_format_cnt(&bufputc_ctx, &cntputc_ctx, p, valist);
                if (p == end) {
                    // failed to format, just print the char
                    error(CODE_FORMAT_ERROR, "log_markdown: failed to format string variable at %p", p);
                } else {
                    n += (end - p);
                    p = end;
                    continue;
                }
            } else {
                if (heading_start == NULL && style_start == NULL && strike_start == NULL && 
                    code_start == NULL && link_text_start == NULL && link_url_start == NULL) {
                    out = in;
                } else {
                    // don't print yet if were in a style block of some sort
                    // wait until the close tag and determine the style first
                }
            }
        }

        if (!end_of_msg) {
            if (out != '\0') {
                try(stream->write_byte(stream, &out));
                out = '\0';
            }
            n++;
            p++;
        }
    }

    if (stream_write_str(stream, "\n", true) == CODE_STREAM_NOT_WRITABLE) {
        if (stream->can_seek(stream, STREAM_CHANNEL_WRITE)) {
            // if it's a seekable stream, we can just seek back 2 bytes to overwrite the last char
            stream->seek(stream, STREAM_CHANNEL_WRITE, stream->get_pos(stream, STREAM_CHANNEL_WRITE) - 2, NULL);
            stream_write_str(stream, "\n", true);
        } else {
            // going to end up truncating the message and missing a newline...
            // warn(CODE_STREAM_NOT_SEEKABLE, "log_write: failed to seek to beginning of stream");
        }
    }
}

#endif




/********* CLI_WRITER *********/
static void __cli_write(cli_writer_t *self, char *format, ...) {
    va_list valist;
    va_start(valist, format);
    cli_writev(self, self->auto_newline, self->auto_terminate, format, valist);
    va_end(valist);
}

code_t cli_writer_init(cli_writer_t *cli, stream_t *stream, cli_writer_config_t *args) {
    validate(cli != NULL);
    validate(stream != NULL);

    if (args == NULL) {
        args = &CLI_WRITER_CONFIG(); 
    }

    if (args->claim_stream) {
        try_fail(stream_claim(stream, cli));
    }
    cli->stream = stream;
    cli->width = args->width < __CLI_MIN_WIDTH ? __CLI_MIN_WIDTH : args->width;
    cli->auto_newline = args->auto_newline;
    cli->auto_terminate = args->auto_terminate;
    cli->write = __cli_write;

    ansi_log_init(&cli->ansi, cli, args->auto_newline, args->auto_flush);
#if OS_CAPS(CORE_MARKDOWN)
    md_writer_init(&cli->md, &cli->ansi, args->auto_newline, args->auto_flush);
#endif
    return CODE_SUCCESS;
}

code_t cli_newline(cli_writer_t *cli, bool terminate) {
    stream_t *stream = cli->stream;
    code_t result = try(stream_write_str(stream, "\n", terminate));
    
    if (result == CODE_STREAM_NOT_WRITABLE) {
        if (stream->can_seek(stream, STREAM_CHANNEL_WRITE)) {
            // if it's a seekable stream, we can just seek back 2 bytes to overwrite the last char
            stream->seek(stream, STREAM_CHANNEL_WRITE, stream->get_pos(stream, STREAM_CHANNEL_WRITE) - 2, NULL);
            result = try(stream_write_str(stream, "\n", terminate));
        } else {
            // going to end up truncating the message and missing a newline...
            // warn(CODE_STREAM_NOT_SEEKABLE, "log_write: failed to seek to beginning of stream");
        }
    }
    return result;
}

code_t cli_heading(cli_writer_t *cli, cli_heading_t *heading, bool terminate, char *format, va_list valist) {
    validate_not_null(cli, format);
    
    // if both open and close exist, calculate the length of the heading from the avg of them
    // otherwise take whichever is not NULL
    // if open and close are both NULL, just print the format string
    len_t heading_len = (heading->open != NULL && heading->close != NULL) ? 
        ((strnlen(heading->open, cli->width) + strnlen(heading->close, cli->width)) / 2) : 
        (heading->open != NULL ? strnlen(heading->open, cli->width) : 
        (heading->close != NULL ? strnlen(heading->close, cli->width) : 0));

    if (heading->newline_before) {
        try_fail(cli_newline(cli, false));
    }

    if (heading->open != NULL) {
        try_fail(cli_write(cli, true, false, (char*)heading->open));
    }
    
    // TODO: walls and headings should be a single char, not a string to allow for more flexibility
    // to resize to the current cli width

    // TODO: option to center the heading msg in the heading space
    if (heading_len > 0) {
        if (heading->walls != NULL) {
            len_t wall_len = strnlen(heading->walls, cli->width / 4);
            heading_len -= (wall_len * 2);
        }

        len_t msg_len = strnlen(format, cli->width);
        
        if (msg_len > 0 && (msg_len < heading_len)) {
            // heading_len should now be the amount of whitespace remaining in the header
            // minus the walls and msg, so use half of it to pad the msg to the center
            heading_len -= msg_len;
            len_t pad_len = heading_len / 2;

            if (heading->walls != NULL) {
                try_fail(cli_write(cli, false, false, (char*)heading->walls));
            }

            if (pad_len > cli->width) {
                // something went wrong...
                pad_len = 0;
            }

            if (pad_len > 0) {
                char pad[pad_len + 1];
                memset(pad, ' ', pad_len);
                pad[pad_len] = '\0';

                try_fail(cli_write(cli, false, false, pad));
                try_fail(cli_writev(cli, heading->walls == NULL, false, format, valist));

                if (heading->walls != NULL) {
                    try_fail(cli_write(cli, false, false, pad));
                    try_fail(cli_write(cli, true, false, (char*)heading->walls));
                }
            } else {
                // if we reach here something went wrong, just print the msg
                try_fail(cli_writev(cli, true, false, format, valist));
            }
        }
    } else {
        try_fail(cli_writev(cli, true, false, format, valist));
    }

    if (heading->close != NULL) {
        try_fail(cli_write(cli, true, !heading->newline_after, (char*)heading->close));
    }

    if (heading->newline_after) {
        try_fail(cli_newline(cli, true));
    }

    return CODE_SUCCESS;
}

code_t ansi_log_putc(ansi_log_t *self, char c) {
    return self->stream->write_byte(self->stream, &c);
}

code_t ansi_log_put(ansi_log_t *self, void *c, len_t len) {
    return self->stream->write(self->stream, c, len);
}

code_t cli_put(cli_t *self, void *c, len_t len) {
    return stream_write(self->writer->stream, c, len);
}

code_t cli_putc(cli_t *self, char c) {
    return stream_write_char(self->writer->stream, c);
}

code_t cli_write(cli_writer_t *cli, bool newline, bool terminate, char *format, ...) {
    va_list valist;
    va_start(valist, format);
    code_t ret = cli_writev(cli, newline, terminate, format, valist);
    va_end(valist);
    return ret;
}

code_t cli_writev(cli_writer_t *cli, bool newline, bool terminate, char *format, va_list valist) {
    stream_t *stream = cli->stream;

    try_fail(stream_write_strv(stream, terminate && !newline, format, valist));

    if (newline) {
        cli_newline(cli, terminate);
    }

    return CODE_SUCCESS;
}

void cli_writer_dispose(cli_writer_t *self) {
    // TOOD: verify that we've disposed everything the writer has created
    if (self->stream != NULL) {
        // if the stream is owned by the writer, dispose it
        stream_release(self->stream, self);
        stream_dispose(self->stream);
    }
    self->stream = NULL;
    self->width = 0;
    self->auto_newline = false;
    self->auto_terminate = false;
    self->write = NULL;
}

#if OS_CAPS(CORE_LOG)
static void __cli_log_writev(struct __ilog_writer *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, va_list valist) {
    log->status = LOG_WRITER_STATUS_WRITING;
    icli_log_writer_t *self = log->impl;
    cli_writer_t *cli = self->cli;
    stream_t *stream = cli->stream;

    cli_writev(cli, cli->auto_newline, true, msg, valist);
}

static void __cli_log_write(struct __ilog_writer *log, log_config_t *config, log_severity_t severity, code_t code, char *msg, ...) {
    log->status = LOG_WRITER_STATUS_WRITING;
    va_list valist;
    va_start(valist, msg);
    __cli_log_writev(log, config, severity, code, msg, valist);
    va_end(valist);
}

static code_t __cli_log_flush(struct __ilog_writer *log) {
    log->status = LOG_WRITER_STATUS_FLUSHING;
    icli_log_writer_t *self = log->impl;
    cli_writer_t *cli = self->cli;
    stream_t *stream = cli->stream;

    if (stream->can_flush != NULL && stream->can_flush(stream)) {
        return stream->flush(stream);
    }

    return CODE_UNHANDLED;
}

code_t cli_writer_create_log(cli_writer_t *self, icli_log_writer_t *log_writer, log_config_t *log_config) {
    if (log_config == NULL) {
        log_config = &LOG_CONFIG();
    }
    
    log_writer->cli = self;
    log_writer->base.stream = self->stream;
    log_writer->base.base.config = *log_config;
    log_writer->base.base.impl = log_writer;
    log_writer->base.base.type = LOG_WRITER_TYPE_CLI;
    log_writer->base.base.write = __cli_log_write;
    log_writer->base.base.writev = __cli_log_writev;
    log_writer->base.base.flush = __cli_log_flush;
    log_writer->base.base.status = LOG_WRITER_STATUS_IDLE;
}
#endif







/********* CLI_READER *********/
#define __MAX_CMD_IMPL_SIZE_STACK 0


static code_t __cli_cmd_init(cli_cmd_t *cmd, cli_t *cli) {
    cmd->cli = cli;
    cmd->info = NULL;
    cmd->impl = NULL;
    cmd->error_reported = false;
    hashtable_config_t ht_cfg = HASHTABLE_CONFIG();
    ht_cfg.init_capacity = 4; // should be able to know this from the cmd_info
    ht_cfg.key_type = HASHTABLE_KEY_STR;
    return hashtable_init(&cmd->args, &ht_cfg);
}


static bool __msg_wants_help(cli_msg_t *msg) {
    for (int i = 0; i < msg->arg_count; i++) {
        if (strcmp(msg->args[i], "--help") == 0 || strcmp(msg->args[i], "-h") == 0) {
            return true;
        }
    }
    return false;
}

// printed after a command was given bad arguments
static void __print_usage_hint(cli_t *cli, const cli_cmd_info_t *info) {
    cli_cmd_print_usage(cli, info);
    cli_println(cli, "Try '%s --help' for more information.", info->name);
}

static void __cli_reader_process_queue(cli_reader_t *self) {
    cli_cmd_t *cmd = NULL;
    impl_t impl = NULL;
    cli_msg_t *msg = NULL;

    // TODO: any response text should be routed through the CLI writer instead of using the basic logging calls
    if (!self->auto_invoke_cmds && self->on_cmd.subscriber_count == 0) {
        error(CODE_INVALID_STATE, "cli_reader: have %i queued commands but no subscribers for on_cmd, dropping them", self->cmd_queue.count);
        while (self->cmd_queue.count > 0) {
            cli_msg_t *cmd = queue_dequeue(&self->cmd_queue);
            if (cmd == NULL) {
                break;
            }
            cli_msg_dispose(cmd);
            pool_return(&__cli_msg_pool, cmd);
        }
    } else {
        // TODO: should we process all cmds? or just one per update? or a config option to set max?
        
        while (self->cmd_queue.count > 0) {
            msg = queue_dequeue(&self->cmd_queue);
            if (msg == NULL) {
                break;
            }

            event_emit(&self->on_msg, self, msg);

            if (self->auto_parse_cmds) {
                cmd = pool_take(&__cli_cmd_pool);
                if (cmd == NULL) {
                    error(CODE_ALLOC_FAIL, "__cli_reader_process_queue: failed to allocate cli_cmd");
                    break;
                }
                
                __cli_cmd_init(cmd, self->cli);

                // what the user sees goes to the cli (cli_cmd_fail, cli_println), the
                // details go to the log.
                bool run = true;
                const cli_cmd_info_t *known = hashtable_get(&__cli_cmd_reg, (char *)msg->name);

                if (known != NULL && __msg_wants_help(msg)) {
                    // `<command> --help` or `<command> -h`: print the help, don't run it
                    cli_cmd_print_help(self->cli, known);
                    run = false;
                } else if (IS_FAILURE(try(cli_cmd_parse(cmd, msg)))) {
                    run = false;
                    if (cmd->info == NULL) {
                        cli_println(self->cli, "%s: command not found. Type 'help' for a list of commands.", msg->name);
                        event_emit(&self->on_unknown_msg, self, msg);
                    } else {
                        if (!cmd->error_reported) {
                            cli_println(self->cli, "%s: invalid arguments", cmd->info->name);
                        }
                        __print_usage_hint(self->cli, cmd->info);
                        event_emit(&self->on_invalid_cmd, self, cmd);
                    }
                } else {
                    // TODO: chance to cancel auto_invoke here in the return value of the event?                         
                    event_emit(&self->on_cmd, self, cmd);
                }

                if (run && self->auto_invoke_cmds) {
                    if (cmd->info->parse_cmd != NULL && cmd->info->invoke_cmd != NULL) {
                        if (cmd->info->impl_size <= __MAX_CMD_IMPL_SIZE_STACK) {
                            // TODO: use a stack buffer instead of heap for small impls?
                            byte_t tmp[cmd->info->impl_size + 4];
                            impl = (impl_t)tmp;
                        } else {
                            impl = MALLOC0(cmd->info->impl_size);
                        }

                        if (impl == NULL) {
                            error(CODE_ALLOC_FAIL, "cli_reader: failed to allocate impl for %s", cmd->info->name);
                            cli_println(self->cli, "%s: out of memory", cmd->info->name);
                        } else if (IS_FAILURE(try(cmd->info->parse_cmd(cmd, impl)))) {
                            // the command did not accept its arguments
                            if (!cmd->error_reported) {
                                cli_println(self->cli, "%s: invalid arguments", cmd->info->name);
                            }
                            __print_usage_hint(self->cli, cmd->info);
                            event_emit(&self->on_invalid_cmd, self, cmd);
                        } else {
                            cmd->impl = impl;
                            code_t invoke_result = try(cmd->info->invoke_cmd(impl));
                            if (IS_FAILURE(invoke_result) && !cmd->error_reported) {
                                // the command failed without saying why on the cli
                                cli_println(self->cli, "%s: failed (%s). See the log for details.", cmd->info->name, code_to_string(invoke_result));
                            }
                        }
                    } else {
                        error(CODE_INVALID_STATE, "__cli_reader_process_queue: failed to invoke cmd: %s, parse_cmd or invoke_cmd not implemented", cmd->info->name);
                        cli_println(self->cli, "%s: command is not implemented", cmd->info->name);
                    }
                }
            }

            if (impl != NULL) {
                if (cmd != NULL && impl == cmd->impl) {
                    cmd->impl = NULL;
                }
                if (cmd != NULL && cmd->info != NULL) {
                    // only skip free if we know that the impl is on the stack
                    if (cmd->info->impl_size > __MAX_CMD_IMPL_SIZE_STACK) {
                        FREE(impl);
                    }
                } else {
                    // if unsure, try to free it
                    TRY_FREE(impl);
                }
            }
            if (msg != NULL) {
                cli_msg_dispose(msg);
                pool_return(&__cli_msg_pool, msg);
            }
            if (cmd != NULL) {
                cli_cmd_dispose(cmd);
                pool_return(&__cli_cmd_pool, cmd);
            }
        }
    }
}

/*
 * The terminal side of the reader: line editing, echo and the prompt.
 *
 * A terminal emulator only sends keys and shows what comes back, so the echo, the
 * handling of backspace and the prompt are the job of this end (on a unix system the tty
 * line discipline and the shell do it). Everything here runs in task context, see
 * __cli_reader_service.
 */
#define __CHAR_CTRL_C 0x03
#define __CHAR_BELL 0x07
#define __CHAR_BACKSPACE 0x08
#define __CHAR_CTRL_U 0x15
#define __CHAR_ESC 0x1b
#define __CHAR_DEL 0x7f

enum {
    __ESC_NONE = 0,
    // got ESC
    __ESC_START,
    // in a control sequence (ESC [ ... or ESC O ...), waiting for its final byte
    __ESC_SEQ,
};

static bool __cli_reader_echoes(cli_reader_t *self) {
    return self->cli != NULL && self->cli->echo && self->cli->writer != NULL;
}

static void __cli_reader_echo(cli_reader_t *self, const char *text, len_t len) {
    if (__cli_reader_echoes(self)) {
        cli_put(self->cli, (void *)text, len);
    }
}

static void __cli_reader_echo_newline(cli_reader_t *self) {
    if (__cli_reader_echoes(self)) {
        cli_newline(self->cli->writer, false);
    }
}

static void __cli_reader_prompt(cli_reader_t *self) {
    if (self->cli != NULL && self->cli->prompt != NULL && self->cli->writer != NULL) {
        cli_put(self->cli, (void *)self->cli->prompt, strlen(self->cli->prompt));
    }
    self->prompt_shown = true;
}

// removes the last character of the line, and from the screen. a UTF-8 character is
// several bytes in the line but one position on the screen.
static void __cli_reader_erase_char(cli_reader_t *self) {
    if (self->line_len == 0) {
        return;
    }
    while (self->line_len > 1 && ((byte_t)self->line[self->line_len - 1] & 0xc0) == 0x80) {
        self->line_len--;
    }
    self->line_len--;
    __cli_reader_echo(self, "\b \b", 3);
}

// a full line was received: run it
static void __cli_reader_line(cli_reader_t *self) {
    self->line[self->line_len] = '\0';
    self->line_len = 0;

    char *p = self->line;
    while (*p == ' ' || *p == '\t') {
        p++;
    }

    // TODO: without auto_parse_cmds nobody gets the line, there is no on_receive event (yet?)
    if (*p != '\0' && self->auto_parse_cmds) {
        cli_msg_t *msg = pool_take(&__cli_msg_pool);
        if (msg == NULL) {
            error(CODE_ALLOC_FAIL, "cli_reader: failed to allocate command");
            cli_println(self->cli, "out of memory");
        } else if (IS_FAILURE(try(cli_reader_parse_msg(self, self->line, msg)))) {
            cli_println(self->cli, "invalid command line. Type 'help' for a list of commands.");
            cli_msg_dispose(msg);
            pool_return(&__cli_msg_pool, msg);
        } else {
            queue_enqueue(&self->cmd_queue, msg);
            __cli_reader_process_queue(self);
        }
    }

    // a command may have handed the terminal to a program (cli_reader_redirect_input).
    // the prompt comes back when the terminal does.
    if (self->input_sink == NULL) {
        __cli_reader_prompt(self);
    }
}

// one received byte while the terminal belongs to a program in the foreground
static void __cli_reader_input_redirected(cli_reader_t *self, byte_t c) {
    if (c == __CHAR_CTRL_C) {
        __cli_reader_echo(self, "^C", 2);
        __cli_reader_echo_newline(self);
        event_emit(&self->on_interrupt, self, NULL);
        return;
    }

    // enter is sent on as a line feed, whatever the terminal sends for it
    if (c == '\r') {
        c = '\n';
        self->last_was_cr = true;
    } else if (c == '\n' && self->last_was_cr) {
        self->last_was_cr = false;
        return;
    } else {
        self->last_was_cr = false;
    }

    // a full sink drops the byte: nothing here may wait
    if (stream_write(self->input_sink, &c, 1) != CODE_SUCCESS) {
        return;
    }
    if (c == '\n') {
        __cli_reader_echo_newline(self);
    } else if (c >= 0x20 && c != __CHAR_DEL) {
        __cli_reader_echo(self, (char *)&c, 1);
    }
}

// handles one received byte
static void __cli_reader_input(cli_reader_t *self, byte_t c) {
    if (self->input_sink != NULL) {
        __cli_reader_input_redirected(self, c);
        return;
    }

    // escape sequences (arrow keys, function keys, ...) are skipped: there is no cursor
    // movement or history yet, and their bytes must not end up in the line
    if (self->esc_state == __ESC_START) {
        self->esc_state = (c == '[' || c == 'O') ? __ESC_SEQ : __ESC_NONE;
        return;
    } else if (self->esc_state == __ESC_SEQ) {
        if (c >= 0x40 && c <= 0x7e) {
            self->esc_state = __ESC_NONE;
        }
        return;
    } else if (c == __CHAR_ESC) {
        self->esc_state = __ESC_START;
        return;
    }

    bool was_cr = self->last_was_cr;
    self->last_was_cr = false;

    bool is_end = false;
    switch (self->line_ending) {
        case CLI_LINE_ENDING_CR:
            is_end = (c == '\r');
            break;
        case CLI_LINE_ENDING_LF:
            is_end = (c == '\n');
            break;
        case CLI_LINE_ENDING_CRLF:
            if (c == '\n' && was_cr) {
                // second half of a CR LF pair
                return;
            }
            is_end = (c == '\r' || c == '\n');
            self->last_was_cr = (c == '\r');
            break;
        case CLI_LINE_ENDING_NULL:
            is_end = (c == '\0');
            break;
        default:
            break;
    }

    if (is_end) {
        __cli_reader_echo_newline(self);
        __cli_reader_line(self);
    } else if (c == __CHAR_BACKSPACE || c == __CHAR_DEL) {
        __cli_reader_erase_char(self);
    } else if (c == __CHAR_CTRL_C) {
        // drop the line
        self->line_len = 0;
        __cli_reader_echo(self, "^C", 2);
        __cli_reader_echo_newline(self);
        __cli_reader_prompt(self);
    } else if (c == __CHAR_CTRL_U) {
        // erase the line
        while (self->line_len > 0) {
            __cli_reader_erase_char(self);
        }
    } else {
        if (c == '\t') {
            c = ' ';
        }
        if (c < 0x20) {
            // other control characters, and the half of a line ending that is not used
            return;
        }
        if (self->line_len >= CLI_READER_LINE_MAX) {
            char bell = __CHAR_BELL;
            __cli_reader_echo(self, &bell, 1);
            return;
        }
        self->line[self->line_len++] = (char)c;
        __cli_reader_echo(self, (char *)&c, 1);
    }
}

// Takes what the stream has received and handles it: edits the line, echoes, and runs a
// command for every full line. Must be called in task context, a command runs to its end
// in here.
static len_t __cli_reader_service(cli_reader_t *self) {
    len_t read = 0;
    byte_t c = 0;

    if (!self->prompt_shown) {
        __cli_reader_prompt(self);
    }

    while (self->stream->can_read(self->stream)) {
        if (self->stream->read_byte(self->stream, &c) != CODE_SUCCESS) {
            break;
        }
        read++;
        __cli_reader_input(self, c);
    }

    return read;
}

static void __cli_reader_update_callback(timed_func_t *timer) {
    if (timer->state != NULL) {
        __cli_reader_service((cli_reader_t*)timer->state);
    } else {
        error(CODE_NULL_REF, "__cli_reader_update_callback: timer state is NULL");
    }
}

// the info of an arg by its long or short name, or NULL. logs nothing.
static cli_cmd_arg_info_t *__lookup_arg_info(cli_cmd_info_t *info, const char *long_name, const char *short_name) {
    for (int i = 0; i < info->arg_count; i++) {
        cli_cmd_arg_info_t *arg = &info->args[i];
        if ((long_name != NULL && arg->long_name != NULL && strncmp(arg->long_name, long_name, CLI_ARG_MAX_LEN) == 0) ||
            (short_name != NULL && arg->short_name != NULL && strncmp(arg->short_name, short_name, CLI_ARG_MAX_LEN) == 0)) {
            return arg;
        }
    }
    return NULL;
}

static code_t __find_arg_info(cli_cmd_t *cmd, const char *long_name, const char *short_name, cli_cmd_arg_info_t **out_arg_info) {
    validate(cmd != NULL);
    validate(cmd->info != NULL);
    validate(long_name != NULL || short_name != NULL);
    validate(cmd->info->args != NULL || cmd->info->arg_count == 0);

    cli_cmd_arg_info_t *arg = __lookup_arg_info(cmd->info, long_name, short_name);
    if (arg != NULL) {
        if (out_arg_info != NULL) {
            *out_arg_info = arg;
        }
        return CODE_SUCCESS;
    }
    return error(CODE_NOT_FOUND, "cli_cmd_get_arg[%s]: failed to find arg info for %s or %s", cmd->info->name, long_name, short_name);
}

code_t cli_cmd_get_arg(cli_cmd_t *cmd, const char *long_name, const char *short_name, void **out_value) {
    validate(cmd != NULL);
    validate(cmd->info != NULL);
    validate(long_name != NULL || short_name != NULL);
    validate(cmd->info->args != NULL || cmd->info->arg_count == 0);

    if (long_name == NULL) {
        cli_cmd_arg_info_t *arg_info = NULL;
        try_fail(__find_arg_info(cmd, long_name, short_name, &arg_info));
    
        if (arg_info == NULL) {
            return error(CODE_NOT_FOUND, "cli_cmd_get_arg: failed to find arg info for %s or %s", long_name, short_name);
        }

        long_name = arg_info->long_name;
    }

    if (hashtable_try_get(&cmd->args, (char *)long_name, out_value)) {
        return CODE_SUCCESS;
    } else {
        return CODE_NOT_FOUND;
    }
}

code_t cli_cmd_get_str_opt(cli_cmd_t *cmd, const char *long_name, const char *short_name, char **out_value, char *def_value) {
    code_t result = cli_cmd_get_arg(cmd, long_name, short_name, (void **)out_value);
    if (!SUCCESS) {
        if (out_value != NULL) {
            *out_value = def_value;
        }
    }
    return result;
}

code_t cli_cmd_get_str_req(cli_cmd_t *cmd, const char *long_name, const char *short_name, char **out_value) {
    code_t result = cli_cmd_get_str_opt(cmd, long_name, short_name, out_value, NULL);
    if (!SUCCESS) {
        // not on the command line: use the default value of the arg, if it has one
        cli_cmd_arg_info_t *arg_info = __lookup_arg_info(cmd->info, long_name, short_name);
        if (arg_info != NULL && arg_info->default_value != NULL) {
            *out_value = (char *)arg_info->default_value;
            return CODE_SUCCESS;
        }
        return cli_cmd_fail(cmd, CODE_NOT_FOUND, "missing %s", long_name != NULL ? long_name : short_name);
    }
    return CODE_SUCCESS;
}

code_t cli_cmd_get_int8(cli_cmd_t *cmd, const char *long_name, const char *short_name, int8_t *out_value, int8_t def_value) {
    void *value = NULL;
    code_t result = cli_cmd_get_arg(cmd, long_name, short_name, &value);
    if (SUCCESS && value != NULL) {
        *out_value = *(int8_t *)value;
    } else {
        *out_value = def_value;
    }
    return result;
}

code_t cli_cmd_get_int16(cli_cmd_t *cmd, const char *long_name, const char *short_name, int16_t *out_value, int16_t def_value) {
    void *value = NULL;
    code_t result = cli_cmd_get_arg(cmd, long_name, short_name, &value);
    if (SUCCESS && value != NULL) {
        *out_value = *(int16_t *)value;
    } else {
        *out_value = def_value;
    }
    return result;
}

code_t cli_cmd_get_int32(cli_cmd_t *cmd, const char *long_name, const char *short_name, int32_t *out_value, int32_t def_value) {
    void *value = NULL;
    code_t result = cli_cmd_get_arg(cmd, long_name, short_name, &value);
    if (SUCCESS && value != NULL) {
        *out_value = *(int32_t *)value;
    } else {
        *out_value = def_value;
    }
    return result;
}

code_t cli_cmd_get_int64(cli_cmd_t *cmd, const char *long_name, const char *short_name, int64_t *out_value, int64_t def_value) {
    void *value = NULL;
    code_t result = cli_cmd_get_arg(cmd, long_name, short_name, &value);
    if (SUCCESS && value != NULL) {
        *out_value = *(int64_t *)value;
    } else {
        *out_value = def_value;
    }
    return result;
}

code_t cli_cmd_get_bool(cli_cmd_t *cmd, const char *long_name, const char *short_name, bool *out_value, bool def_value) {
    // the arg table holds a pointer to the parsed value
    void *value = NULL;
    code_t result = cli_cmd_get_arg(cmd, long_name, short_name, &value);
    if (SUCCESS && value != NULL) {
        *out_value = *(bool *)value;
    } else {
        *out_value = def_value;
    }
    return result;
}

code_t cli_cmd_get_float(cli_cmd_t *cmd, const char *long_name, const char *short_name, float *out_value, float def_value) {
    // the arg table holds a pointer to the parsed value
    void *value = NULL;
    code_t result = cli_cmd_get_arg(cmd, long_name, short_name, &value);
    if (SUCCESS && value != NULL) {
        *out_value = *(float *)value;
    } else {
        *out_value = def_value;
    }
    return result;
}

code_t cli_cmd_parse(cli_cmd_t *cmd, cli_msg_t *msg) {
    validate(cmd != NULL);
    validate(msg != NULL);
    validate(msg->name != NULL);

    // TODO: write any errors or feedback to the cli writer instead of logging
    cli_t *cli = cmd->cli;
    cli_cmd_info_t *info = hashtable_get(&__cli_cmd_reg, (char *)msg->name);
    if (info == NULL) {
        return error(CODE_NOT_FOUND, "cli_reader: failed to find command info for %s", msg->name);
    }

    validate(strncmp(info->name, msg->name, CLI_ARG_MAX_LEN) == 0);

    // TODO: if we init the cmd here, we could know the number of args to expect for the hashtable size
    cmd->info = info;
    
    char *arg_name = NULL;
    void *arg_value = NULL;
    len_t arg_len = 0;
    index_t arg_pos_count = 0;
    index_t arg_pos_index = -1;
    cli_cmd_arg_info_t *arg_info = NULL;

    for (int j = 0; j < cmd->info->arg_count; j++) {
        if (has_flags(cmd->info->args[j].flags, CLI_ARG_FLAG_POSITIONAL)) {
            arg_pos_count++;
        }
    }

    // TODO: need to go back and make sure that resources are properly disposed when an 
    // error occurs mid-parse. need to free anything that has been allocd before the error
    for (int i = 0; i < msg->arg_count; i++) {
        arg_len = strnlen(msg->args[i], CLI_ARG_MAX_LEN);

        // we don't have an arg info, so we need to find the next arg
        if (arg_info == NULL) {
            // long option arg name
            if (arg_len > 2 && msg->args[i][0] == '-' && msg->args[i][1] == '-') {
                if (arg_name != NULL) {
                    return cli_cmd_fail(cmd, CODE_PARSE_FAIL, "option '%s' needs a value", arg_name);
                }
                
                arg_name = msg->args[i];
                arg_info = __lookup_arg_info(cmd->info, arg_name, NULL);
                if (arg_info == NULL) {
                    return cli_cmd_fail(cmd, CODE_PARSE_FAIL, "unknown option '%s'", arg_name);
                }
            // short option arg name / flag
            } else if (arg_len > 1 && msg->args[i][0] == '-') {
                if (arg_name != NULL) {
                    return cli_cmd_fail(cmd, CODE_PARSE_FAIL, "option '%s' needs a value", arg_name);
                }

                arg_name = msg->args[i];
                arg_info = __lookup_arg_info(cmd->info, NULL, arg_name);
                if (arg_info == NULL) {
                    return cli_cmd_fail(cmd, CODE_PARSE_FAIL, "unknown option '%s'", arg_name);
                }
                
                // args are keyed by their long name, so we need to set the arg_name to the long name
                arg_name = (char *)arg_info->long_name;
                // cmd->flags = mem->realloc(cmd->flags, sizeof(char *) * (cmd->flag_count + 1));
                // cmd->flags[cmd->flag_count] = msg->args[i];
                // cmd->flag_count++;
            // standard arg name or value
            } else {
                // a bare word. it is the name of an arg that is written without dashes, or
                // (most of the time) the value of the next positional arg.
                for (int j = 0; j < cmd->info->arg_count; j++) {
                    if (!has_flags(cmd->info->args[j].flags, CLI_ARG_FLAG_POSITIONAL) &&
                        strncmp(cmd->info->args[j].long_name, msg->args[i], CLI_ARG_MAX_LEN) == 0) {
                        arg_info = &cmd->info->args[j];
                        arg_name = msg->args[i];
                        break;
                    }
                }
            }

            if (arg_info == NULL) {
                // positional values are matched to the positional args in the order that
                // both are written
                arg_pos_index++;
                if (arg_pos_index >= arg_pos_count) {
                    return cli_cmd_fail(cmd, CODE_PARSE_FAIL, "unexpected argument '%s'", msg->args[i]);
                }
                index_t pos = 0;
                for (int j = 0; j < cmd->info->arg_count; j++) {
                    if (has_flags(cmd->info->args[j].flags, CLI_ARG_FLAG_POSITIONAL)) {
                        if (pos == arg_pos_index) {
                            arg_info = &cmd->info->args[j];
                            arg_name = (char *)arg_info->long_name;
                            arg_value = msg->args[i];
                            break;
                        }
                        pos++;
                    }
                }
                
                if (arg_info == NULL || arg_value == NULL) {
                    return error(CODE_PARSE_FAIL, "cli_reader: found arg '%s' but no matching arg info", msg->args[i]);
                }
            }

            if (arg_value == NULL) {
                if (has_flags(arg_info->flags, CLI_ARG_FLAG_NO_VALUE)) {
                    // this is a flag, so it's presence is the value
                    arg_value = mem->alloc(1);
                    if (arg_value == NULL) {
                        return error(CODE_ALLOC_FAIL, "cli_reader: failed to allocate arg value for '%s'", arg_info->long_name);
                    }
                    (*(bool*)arg_value) = true;
                }
            }
        } else {
            // we have an arg info, so the next arg should be its value
            arg_value = msg->args[i];
        }

        // if we have an arg info and a value, we can set the value
        if (arg_info != NULL && arg_value != NULL) {
            // if the arg is not a string data type, attempt to parse it to it's actual type
            if (!has_flags(arg_info->flags, CLI_ARG_FLAG_NO_VALUE) && !datatype_is_str(arg_info->datatype)) {
                len_t arg_size = datatype_get_size(arg_info->datatype, arg_len, arg_value);
                if (arg_size == 0) {
                    return cli_cmd_fail(cmd, CODE_PARSE_FAIL, "invalid value '%s' for '%s'", (char *)arg_value, arg_info->long_name);
                }
                void *arg_alloc = mem->alloc(arg_size);
                if (arg_alloc == NULL) {
                    return error(CODE_ALLOC_FAIL, "cli_reader: failed to allocate arg value for '%s'", arg_info->long_name);
                }

                if (datatype_is_int(arg_info->datatype)) {
                    if (arg_size <= 4) {
                        int32_t value = atoi(arg_value);
                        memcpy(arg_alloc, &value, arg_size);
                    } else if (arg_size <= 8) {
                        int64_t value = atoll(arg_value);
                        memcpy(arg_alloc, &value, arg_size);
                    } else {
                        return error(CODE_PARSE_FAIL, "cli_reader: found arg '%s' but value is too large", arg_info->long_name);
                    }
                } else if (datatype_is_decimal(arg_info->datatype)) {
                    if (arg_size <= 4) {
                        float value = atoff(arg_value);
                        memcpy(arg_alloc, &value, arg_size);
                    } else if (arg_size <= 8) {
                        double value = atof(arg_value);
                        memcpy(arg_alloc, &value, arg_size);
                    } else {
                        return error(CODE_PARSE_FAIL, "cli_reader: found arg '%s' but value is too large", arg_info->long_name);
                    }                       
                } else if (datatype_is_bool(arg_info->datatype)) {
                    if (arg_size != 1) {
                        return error(CODE_PARSE_FAIL, "cli_reader: found arg '%s' but value is not a bool", arg_info->long_name);
                    }
                    bool value = (strcmp(arg_value, "true") == 0 || strcmp(arg_value, "1") == 0);
                    memcpy(arg_alloc, &value, arg_size);
                } else {
                    return error(CODE_PARSE_FAIL, "cli_reader: found arg '%s' but value is not a string", arg_info->long_name);
                }

                arg_value = arg_alloc;
            }

            if (has_flags(arg_info->flags, CLI_ARG_FLAG_MULTI_VALUES)) {
                arraylist_t *list = hashtable_get(&cmd->args, arg_name);

                if (list == NULL) {
                    arraylist_config_t list_cfg = ARRAYLIST_CONFIG();
                    list_cfg.init_capacity = 2;
                    list_cfg.item_type.datatype = DATATYPE_PTR;
                    list_cfg.item_type.size_hint = sizeof(char *);
                    list = arraylist_create(&list_cfg);
                    if (list == NULL) {
                        return error(CODE_ALLOC_FAIL, "cli_reader: failed to allocate list for arg %s", arg_name);
                    }
                    try_fail(hashtable_insert(&cmd->args, arg_name, list));
                }

                try_fail(arraylist_add(list, arg_value));
            } else {
                if (arg_value == msg->args[i]) {
                    // a string value still points into the msg, which frees its args in
                    // cli_msg_dispose. cli_cmd_dispose frees every value in the table, so
                    // the table gets its own copy.
                    len_t value_len = strnlen(arg_value, CLI_ARG_MAX_LEN);
                    char *value_copy = mem->alloc(value_len + 1);
                    if (value_copy == NULL) {
                        return error(CODE_ALLOC_FAIL, "cli_reader: failed to allocate arg value for '%s'", arg_info->long_name);
                    }
                    memcpy(value_copy, arg_value, value_len);
                    value_copy[value_len] = '\0';
                    arg_value = value_copy;
                }
                try_fail(hashtable_insert(&cmd->args, arg_name, arg_value));
            }

            arg_info = NULL;
            arg_value = NULL;
            arg_name = NULL;
        }
        
        // if (arg_name != NULL) {
        //     // long option or standard arg value
        //     if_not_try(hashtable_insert(&cmd->args, arg_name, msg->args[i])) {
        //         void *existing_arg = hashtable_get(&cmd->args, arg_name);

        //         // if we fail to insert, likely the arg already exists. attempt to make it a list
        //         if (existing_arg != NULL) {
        //             arraylist_config_t list_cfg = ARRAYLIST_CONFIG();
        //             list_cfg.init_capacity = 2;
        //             list_cfg.item_type.datatype = DATATYPE_PTR;
        //             list_cfg.item_type.size_hint = sizeof(char *);
        //             arraylist_t *list = arraylist_create(&list_cfg);
        //             if (list == NULL) {
        //                 return error(CODE_ALLOC_FAIL, "cli_reader: failed to allocate list for arg %s", arg_name);
        //             }
        //             arraylist_add(list, existing_arg);
        //             arraylist_add(list, msg->args[i]);
        //             hashtable_set(&cmd->args, arg_name, list);
        //         } else {
        //             return error(_os_code, "cli_reader: failed to insert arg %s", arg_name);
        //         }
        //     }
        //     arg_name = NULL;
        // } else if (short_name != NULL) {
        //     for (int j = 0; j < cmd->info->arg_count; j++) {
        //         if (strncmp(cmd->info->args[j].short_name, short_name, CLI_ARG_MAX_LEN) == 0) {
        //             // found the arg, set the value
        //             hashtable_set(&cmd->args, cmd->info->args[j].long_name, msg->args[i]);
        //             break;
        //         }
        //     }
        //     short_name = NULL;
        // } else {
        //     arg_name = msg->args[i];
        // }
    }

    if (arg_info != NULL) {
        // the line ended on an option that takes a value
        return cli_cmd_fail(cmd, CODE_PARSE_FAIL, "option '%s' needs a value", arg_info->long_name);
    }

    // validate parsed cmd. a required arg that has a default value may be left out
    // (see cli_cmd_get_str_req).
    for (int i = 0; i < cmd->info->arg_count; i++) {
        if (has_flags(cmd->info->args[i].flags, CLI_ARG_FLAG_REQUIRED) && cmd->info->args[i].default_value == NULL) {
            if (hashtable_get(&cmd->args, (void *)cmd->info->args[i].long_name) == NULL) {
                return cli_cmd_fail(cmd, CODE_PARSE_FAIL, "missing %s '%s'", 
                    has_flags(cmd->info->args[i].flags, CLI_ARG_FLAG_POSITIONAL) ? "argument" : "option", cmd->info->args[i].long_name);
            }
        }
    }
    
    return CODE_SUCCESS;
}

code_t cli_reader_parse_msg(cli_reader_t *self, char *cmd, cli_msg_t *out_cmd) {
    validate(self != NULL);
    validate(cmd != NULL);
    validate(out_cmd != NULL);

    char *p = cmd;
    char *cmd_start = NULL;
    char *cmd_end = NULL;
    char *arg_start = NULL;
    char *arg_end = NULL;
    char *arg = NULL;
    bool in_quotes = false;

    // Initialize the output command structure
    if (out_cmd->name != NULL) {
        warn("cli_reader: command name already set, overwriting");
        TRY_FREE(out_cmd->name);
        out_cmd->name = NULL;
    }
    if (out_cmd->args != NULL) {
        warn("cli_reader: command args already set, overwriting");
        for (int i = 0; i < out_cmd->arg_count; i++) {
            TRY_FREE(out_cmd->args[i]);
        }
        TRY_FREE(out_cmd->args);
        out_cmd->args = NULL;
    }
    out_cmd->arg_count = 0;

    // Parse the command
    while (*p != '\0') {
        if (cmd_start == NULL && !is_space(*p)) {
            cmd_start = p;
        }

        if (cmd_start != NULL && (is_space(*p) || *(p + 1) == '\0')) {
            cmd_end = (is_space(*p)) ? p : p + 1;
            break;
        }
        p++;
    }

    if (cmd_start != NULL && cmd_end != NULL) {
        len_t cmd_len = cmd_end - cmd_start;
        if (cmd_len > CLI_ARG_MAX_LEN) {
            return error(CODE_INVALID_PARAM, "cli_reader: command name: '%.*s' too long", cmd_len, cmd_start);
        } else if (cmd_len == 0) {
            return error(CODE_INVALID_PARAM, "cli_reader: command name is empty");
        }
        out_cmd->name = (char *)MALLOC(cmd_len + 1);
        strncpy(out_cmd->name, cmd_start, cmd_len);
        out_cmd->name[cmd_len] = '\0';
    }

    // Parse the arguments: words separated by whitespace. a word in double quotes can
    // hold whitespace. the scan never goes past the terminator of the line: the buffer
    // behind it still holds what is left of earlier, longer lines.
    p = cmd_end;
    while (p != NULL && *p != '\0') {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
            p++;
        }
        if (*p == '\0') {
            break;
        }

        in_quotes = (*p == '"');
        if (in_quotes) {
            p++;
        }
        arg_start = p;
        while (*p != '\0' && (in_quotes ? (*p != '"') : !(*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n'))) {
            p++;
        }
        arg_end = p;
        if (*p != '\0') {
            // step over the closing quote or the whitespace
            p++;
        }

        len_t arg_len = arg_end - arg_start;
        if (arg_len > CLI_ARG_MAX_LEN) {
            return error(CODE_INVALID_PARAM, "cli_reader: arg: '%.*s' too long", arg_len, arg_start);
        }
        arg = (char *)mem->alloc(arg_len + 1);
        if (arg == NULL) {
            return error(CODE_ALLOC_FAIL, "cli_reader: failed to allocate arg");
        }
        memcpy(arg, arg_start, arg_len);
        arg[arg_len] = '\0';

        // Add the argument to the output command structure
        out_cmd->args = (char **)mem->realloc(out_cmd->args, sizeof(char *) * (out_cmd->arg_count + 1));
        out_cmd->args[out_cmd->arg_count] = arg;
        out_cmd->arg_count++;
    }

    // if (arg_start != NULL && arg_end == NULL) {
    //     arg_end = p;
    //     len_t arg_len = arg_end - arg_start;
    //     if (arg_len > CLI_ARG_MAX_LEN) {
    //         return error(CODE_INVALID_PARAM, "cli_reader: arg: '%.*s' too long", arg_len, cmd_start);
    //     }
    //     arg = (char *)mem->alloc(arg_len + 1);
    //     strncpy(arg, arg_start, arg_len);
    //     arg[arg_len] = '\0';

    //     // Add the argument to the output command structure
    //     out_cmd->args = (char **)mem->realloc(out_cmd->args, sizeof(char *) * (out_cmd->arg_count + 1));
    //     out_cmd->args[out_cmd->arg_count] = arg;
    //     out_cmd->arg_count++;
    // }

    return CODE_SUCCESS;
}

code_t cli_reader_redirect_input(cli_reader_t *self, stream_t *sink) {
    validate_not_null(self, sink);
    self->line_len = 0;
    self->esc_state = __ESC_NONE;
    self->input_sink = sink;
    return CODE_SUCCESS;
}

code_t cli_reader_release_input(cli_reader_t *self) {
    validate_not_null(self);
    if (self->input_sink == NULL) {
        return CODE_NO_CHANGE;
    }
    self->input_sink = NULL;
    self->line_len = 0;
    self->esc_state = __ESC_NONE;
    __cli_reader_prompt(self);
    return CODE_SUCCESS;
}

code_t cli_reader_update(cli_reader_t *self) {
    validate(self != NULL);
    validate(self->stream != NULL);
    validate(self->stream->can_read != NULL);
    validate(self->line != NULL);

    __cli_reader_service(self);

    return CODE_SUCCESS;
}

code_t cli_reader_init(cli_reader_t *self, stream_t *input_stream, cli_reader_config_t *config) {
    validate(self != NULL);
    validate(input_stream != NULL);
    validate(input_stream->can_read != NULL && has_flags(input_stream->cfg.caps, STREAM_CAPS_READ));

    if (config == NULL) {
        config = &CLI_READER_CONFIG();
    }
    
    if (config->claim_stream) {
        try_fail(stream_claim(input_stream, self));
    }

    self->line_ending = config->line_ending;
    self->auto_newline = config->auto_newline;
    self->auto_terminate = config->auto_terminate;
    self->auto_parse_cmds = config->auto_parse_cmds;
    self->auto_invoke_cmds = config->auto_invoke_cmds;

    self->stream = input_stream;
    // event_init(&self->on_receive);
    event_init(&self->on_cmd);


    queue_config_t queue_cfg = QUEUE_CONFIG();
    queue_cfg.auto_expand = true;
    queue_cfg.init_capacity = 4;
    try_fail(queue_init(&self->cmd_queue, &queue_cfg));
    
    self->line = (char *)MALLOC(CLI_READER_LINE_MAX + 1);
    if (self->line == NULL) {
        return error(CODE_ALLOC_FAIL, "cli_reader_init: failed to allocate the line buffer");
    }
    self->line_len = 0;
    self->esc_state = __ESC_NONE;
    self->last_was_cr = false;
    self->prompt_shown = false;
    self->input_sink = NULL;
    event_init(&self->on_interrupt);

    // the stream is polled once a frame, in task context. its interrupt (if it has one)
    // only buffers what it receives, nothing of the cli runs in there.
    timed_func_init(&self->timed_func, TIMED_TRIGGER_REL_FRAME, TIMED_ARGS_FRAME(1), TIMED_REPEAT_REL_FRAME, TIMED_ARGS_FRAME(1), __cli_reader_update_callback, self);
    if (config->auto_update) {
        if (timed_func_register(&self->timed_func) == ID32_INVALID) {
            return error(CODE_INVALID_STATE, "cli_reader_init: failed to register the update function");
        }
    }

    return CODE_SUCCESS;
}

// len_t cli_reader_read_available(cli_reader_t *self, void *buf, len_t max_len, bool wait_for_data) {
//     stream_t *stream = self->stream;
//     validate(stream->can_read != NULL && stream->can_read(stream));
//     len_t read = 0;

//     while (!read < max_len) {
//         if (stream->can_read(stream)) {
//             read = __cli_reader_read_available(self);
//         }

//         // wait for data to be available
//         if (wait_for_data) {
//             sleep_us(100);
//         } else {
//             break;
//         }
//     }

//     return read;
// }

void cli_reader_dispose(cli_reader_t *self) {
    if (self == NULL) return;

    if (self->timed_func.id != ID32_INVALID) {
        timed_func_stop(self->timed_func.id);
    }
    if (self->line != NULL) {
        FREE(self->line);
        self->line = NULL;
    }

    if (self->stream != NULL) {
        stream_release(self->stream, self);
        stream_dispose(self->stream);
        self->stream = NULL;
    }
}





void cli_msg_dispose(cli_msg_t *cmd) {
    if (cmd->name != NULL) {
        FREE(cmd->name);
    }

    if (cmd->args != NULL) {
        for (int i = 0; i < cmd->arg_count; i++) {
            if (cmd->args[i] != NULL) {
                FREE(cmd->args[i]);
            }
        }
        FREE(cmd->args);
    }
    cmd->name = NULL;
    cmd->args = NULL;
    cmd->arg_count = 0;
}

void cli_cmd_dispose(cli_cmd_t *cmd) {
    if (cmd == NULL) return;

    hashtable_dispose(&cmd->args, true);

    if (cmd->impl != NULL) {
        TRY_FREE(cmd->impl);
    }
    cmd->impl = NULL;
    cmd->cli = NULL;
    cmd->info = NULL;
}


/********* CLI OUTPUT AND HELP *********/
#define __CLI_LINE_MAX 200
// column where the description starts in help listings
#define __CLI_HELP_DESC_COL 26

static code_t __cli_printv(cli_t *cli, bool newline, const char *format, va_list valist) {
    if (cli == NULL || cli->writer == NULL) {
        return CODE_NULL_REF;
    }
    return cli_writev(cli->writer, newline, false, (char *)format, valist);
}

code_t cli_print(cli_t *cli, const char *format, ...) {
    va_list valist;
    va_start(valist, format);
    code_t result = __cli_printv(cli, false, format, valist);
    va_end(valist);
    return result;
}

code_t cli_println(cli_t *cli, const char *format, ...) {
    va_list valist;
    va_start(valist, format);
    code_t result = __cli_printv(cli, true, format, valist);
    va_end(valist);
    return result;
}

code_t cli_notify(cli_t *cli, const char *format, ...) {
    if (cli == NULL || cli->writer == NULL) {
        return CODE_NULL_REF;
    }

    // leave the line with the prompt and whatever is typed on it
    cli_newline(cli->writer, false);

    va_list valist;
    va_start(valist, format);
    code_t result = __cli_printv(cli, true, format, valist);
    va_end(valist);

    // and give the user their line back, unless the terminal is with a program
    cli_reader_t *reader = cli->reader;
    if (reader != NULL && reader->input_sink != NULL) {
        return result;
    }
    if (cli->prompt != NULL) {
        cli_put(cli, (void *)cli->prompt, strlen(cli->prompt));
    }
    if (reader != NULL) {
        reader->prompt_shown = true;
        if (cli->echo && reader->line != NULL && reader->line_len > 0) {
            cli_put(cli, reader->line, reader->line_len);
        }
    }
    return result;
}

code_t cli_cmd_print(cli_cmd_t *cmd, const char *format, ...) {
    validate_not_null(cmd);
    va_list valist;
    va_start(valist, format);
    code_t result = __cli_printv(cmd->cli, false, format, valist);
    va_end(valist);
    return result;
}

code_t cli_cmd_println(cli_cmd_t *cmd, const char *format, ...) {
    validate_not_null(cmd);
    va_list valist;
    va_start(valist, format);
    code_t result = __cli_printv(cmd->cli, true, format, valist);
    va_end(valist);
    return result;
}

code_t cli_cmd_fail(cli_cmd_t *cmd, code_t code, const char *format, ...) {
    char msg[__CLI_LINE_MAX];
    va_list valist;
    va_start(valist, format);
    vsnprintf(msg, sizeof(msg), format, valist);
    va_end(valist);

    if (!IS_FAILURE(code)) {
        code = CODE_ERROR;
    }

    const char *name = (cmd != NULL && cmd->info != NULL) ? cmd->info->name : "cli";
    if (cmd != NULL) {
        // the user gets one plain line, in the way shell commands report: `name: what`
        cli_println(cmd->cli, "%s: %s", name, msg);
        cmd->error_reported = true;
    }
    // the log gets the same line with the code
    return error(code, "%s: %s", name, msg);
}

void cli_cmd_print_usage(cli_t *cli, const cli_cmd_info_t *info) {
    if (info == NULL) {
        return;
    }
    cli_println(cli, "Usage: %s", info->usage != NULL ? info->usage : info->name);
}

// one line of a help listing: the left part padded to the description column
static void __print_help_line(cli_t *cli, const char *left, const char *desc) {
    char line[__CLI_LINE_MAX];
    int len = snprintf(line, sizeof(line), "  %s", left);
    if (len < 0) {
        return;
    }
    if (len >= (int)sizeof(line)) {
        len = sizeof(line) - 1;
    }
    if (desc != NULL && desc[0] != '\0') {
        // at least two spaces between the two parts
        do {
            if (len < (int)sizeof(line) - 1) {
                line[len++] = ' ';
            }
        } while (len < __CLI_HELP_DESC_COL && len < (int)sizeof(line) - 1);
        line[len] = '\0';
        snprintf(line + len, sizeof(line) - len, "%s", desc);
    }
    cli_println(cli, "%s", line);
}

static void __print_arg_help(cli_t *cli, const cli_cmd_arg_info_t *arg) {
    char left[96];
    char desc[__CLI_LINE_MAX];
    int len = 0;

    if (has_flags(arg->flags, CLI_ARG_FLAG_POSITIONAL)) {
        len = snprintf(left, sizeof(left), "%s", arg->long_name);
    } else {
        if (arg->short_name != NULL) {
            len = snprintf(left, sizeof(left), "%s, %s", arg->short_name, arg->long_name);
        } else {
            len = snprintf(left, sizeof(left), "    %s", arg->long_name);
        }
        if (!has_flags(arg->flags, CLI_ARG_FLAG_NO_VALUE) && len > 0 && len < (int)sizeof(left)) {
            // the values an option takes: `<a|b>` if they are listed, `<value>` if not
            len += snprintf(left + len, sizeof(left) - len, " <");
            if (arg->valid_values != NULL && arg->valid_values[0] != NULL) {
                for (int i = 0; arg->valid_values[i] != NULL && len < (int)sizeof(left); i++) {
                    len += snprintf(left + len, sizeof(left) - len, "%s%s", i > 0 ? "|" : "", arg->valid_values[i]);
                }
            } else if (len < (int)sizeof(left)) {
                len += snprintf(left + len, sizeof(left) - len, "value");
            }
            if (len < (int)sizeof(left)) {
                snprintf(left + len, sizeof(left) - len, ">");
            }
        }
    }

    bool show_default = arg->default_value != NULL && !has_flags(arg->flags, CLI_ARG_FLAG_NO_VALUE);
    snprintf(desc, sizeof(desc), "%s%s%s%s", 
        arg->description != NULL ? arg->description : "", 
        show_default ? " (default: " : "", 
        show_default ? arg->default_value : "", 
        show_default ? ")" : "");
    __print_help_line(cli, left, desc);
}

void cli_cmd_print_help(cli_t *cli, const cli_cmd_info_t *info) {
    if (info == NULL) {
        return;
    }
    cli_cmd_print_usage(cli, info);
    if (info->help != NULL || info->description != NULL) {
        cli_println(cli, "%s", info->help != NULL ? info->help : info->description);
    }

    // positional args first, then the options
    for (int pass = 0; pass < 2; pass++) {
        bool positional = (pass == 0);
        bool heading = false;
        for (int i = 0; i < info->arg_count; i++) {
            const cli_cmd_arg_info_t *arg = &info->args[i];
            if (has_flags(arg->flags, CLI_ARG_FLAG_POSITIONAL) != positional) {
                continue;
            }
            if (!heading) {
                cli_println(cli, "");
                cli_println(cli, positional ? "Arguments:" : "Options:");
                heading = true;
            }
            __print_arg_help(cli, arg);
        }
        if (!positional) {
            if (!heading) {
                cli_println(cli, "");
                cli_println(cli, "Options:");
            }
            __print_help_line(cli, "-h, --help", "Show this help");
        }
    }
}

#define __CLI_LIST_CMDS_MAX 64

void cli_print_cmds(cli_t *cli) {
    const cli_cmd_info_t *infos[__CLI_LIST_CMDS_MAX];
    int count = 0;

    iterator_t itr;
    if_try(hashtable_get_iterator(&__cli_cmd_reg, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_TARGET_CONTAINER_ITEM, ITERATOR_DIR_FORWARD)) {
        while (iterator_next(&itr) && count < __CLI_LIST_CMDS_MAX) {
            const cli_cmd_info_t *info = (const cli_cmd_info_t *)itr.current;
            if (info == NULL || info->name == NULL) {
                continue;
            }
            // keep the list sorted by name as it is filled
            int pos = count;
            while (pos > 0 && strcmp(infos[pos - 1]->name, info->name) > 0) {
                infos[pos] = infos[pos - 1];
                pos--;
            }
            infos[pos] = info;
            count++;
        }
    }

    cli_println(cli, "Commands:");
    for (int i = 0; i < count; i++) {
        __print_help_line(cli, infos[i]->name, infos[i]->description);
    }
    cli_println(cli, "");
    cli_println(cli, "Type 'help <command>' or '<command> --help' for details.");
}

typedef struct {
    cli_cmd_t *cmd;
    char *name;
} cli_help_cmd_t;

static code_t __help_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    cli_help_cmd_t *self = (cli_help_cmd_t *)impl;
    self->cmd = cmd;
    cli_cmd_get_str_opt(cmd, "command", NULL, &self->name, NULL);
    return CODE_SUCCESS;
}

static code_t __help_cmd_invoke(impl_t impl) {
    cli_help_cmd_t *self = (cli_help_cmd_t *)impl;
    if (self->name == NULL) {
        cli_print_cmds(self->cmd->cli);
        return CODE_SUCCESS;
    }
    const cli_cmd_info_t *info = hashtable_get(&__cli_cmd_reg, self->name);
    if (info == NULL) {
        return cli_cmd_fail(self->cmd, CODE_NOT_FOUND, "no such command '%s'. Type 'help' for a list of commands.", self->name);
    }
    cli_cmd_print_help(self->cmd->cli, info);
    return CODE_SUCCESS;
}

// registered for every cli in __cli_init
static const cli_cmd_info_t __help_cmd_info = {
    .name = "help",
    .description = "List the commands, or show the help of one",
    .usage = "help [COMMAND]",
    .help = "Without an argument, lists the available commands. With the name of a command, shows what it does and the arguments it takes.",
    .impl_size = sizeof(cli_help_cmd_t),
    .arg_count = 1,
    .args = {
        CLI_ARG2("command", false, CLI_ARG_FLAG_POSITIONAL | CLI_ARG_FLAG_SINGLE_VALUE, .datatype = DATATYPE_STRING, .description = "Command to show the help of"),
    },
    .parse_cmd = __help_cmd_parse,
    .invoke_cmd = __help_cmd_invoke,
};

code_t cli_cmd_register(const cli_cmd_info_t *cmd_info) {
    validate(cmd_info != NULL);
    validate(cmd_info->name != NULL);

    if (hashtable_insert(&__cli_cmd_reg, (void *)cmd_info->name, (void *)cmd_info) == CODE_SUCCESS) {
        return CODE_SUCCESS;
    } else {
        return error(CODE_ALLOC_FAIL, "cli_cmd_register: failed to register command %s", cmd_info->name);
    }
}

static char *__cli_cmd_get_log_tag(void *state) {
    cli_cmd_t *cmd = (cli_cmd_t *)state;
    if (cmd == NULL) {
        return "(null)";
    }
    if (cmd->info != NULL) {
        return (char *)cmd->info->name;
    } else {
        return "(unknown)";
    }
}





/*******************************
 ** CLI text measuring helpers **
 *******************************/
// The table functions are in cli_table.c

int cli_span_len(const char *s, bool *out_visible) {
    bool visible = false;
    int len = 0;

    if (s != NULL && *s != CHAR_TERM) {
        const unsigned char *u = (const unsigned char *)s;
        if (*s == ANSI_ESCAPE_CHAR) {
            if (u[1] == '[') {
                // CSI sequence: ESC [, then parameter and intermediate bytes (0x20-0x3F),
                // then one final byte (0x40-0x7E). 'm' is the final byte for styles.
                len = 2;
                while (u[len] >= 0x20 && u[len] <= 0x3F) {
                    len++;
                }
                if (u[len] >= 0x40 && u[len] <= 0x7E) {
                    len++;
                }
            } else {
                // any other escape is treated as ESC plus one character
                len = u[1] != CHAR_TERM ? 2 : 1;
            }
        } else {
            visible = true;
            len = utf8_validate_cz(s);
            if (len <= 0) {
                // not valid UTF-8: step over the single byte so callers always make progress
                len = 1;
            }
        }
    }

    if (out_visible != NULL) {
        *out_visible = visible;
    }
    return len;
}

int cli_display_length(const char *s, int max_len, int *out_bytes) {
    int bytes = 0;
    int chars = 0;

    while (s != NULL && s[bytes] != CHAR_TERM) {
        bool visible;
        int len = cli_span_len(s + bytes, &visible);

        if (max_len > 0 && bytes + len > max_len) {
            // the next character or escape sequence does not fit in the byte limit
            break;
        }
        if (visible) {
            if (max_len < 0 && chars >= -max_len) {
                break;
            }
            chars++;
        }
        bytes += len;
    }

    if (out_bytes != NULL) {
        *out_bytes = bytes;
    }
    return chars;
}

int cli_extract(char *dst, const char *src, int start, int max_chars) {
    if (src == NULL || start < 0) {
        return CODE_INVALID_ARGS;
    }

    int index = 0;
    int chars = 0;
    int bytes = 0;

    for (const char *s = src; *s != CHAR_TERM;) {
        bool visible;
        int len = cli_span_len(s, &visible);

        if (visible) {
            if (index >= start) {
                if ((max_chars > 0 && chars >= max_chars) || (max_chars < 0 && bytes + len > -max_chars)) {
                    break;
                }
                if (dst != NULL) {
                    MEMCPY(dst + bytes, s, len);
                }
                bytes += len;
                chars++;
            }
            index++;
        }
        s += len;
    }

    if (dst != NULL) {
        dst[bytes] = CHAR_TERM;
    }
    return chars;
}


code_t cli_init(cli_t *cli, cli_reader_t *reader, cli_writer_t *writer) {
    validate(cli != NULL);
    validate(reader != NULL || writer != NULL);
    cli->reader = reader;
    cli->writer = writer;
    
    if (reader != NULL) {
        reader->cli = cli;
    }
    if (writer != NULL) {
        writer->cli = cli;
    }

#if OS_CAPS(CORE_LOG)
    log_config_t log_config = LOG_CONFIG();
    log_config.get_tag = __cli_cmd_get_log_tag;

    cli_writer_create_log(writer, &cli->log_writer, &log_config);
#endif
}

void cli_dispose(cli_t *cli) {
    if (cli->reader != NULL) {
        cli_reader_dispose(cli->reader);
    }
    if (cli->writer != NULL) {
        cli_writer_dispose(cli->writer);
    }
    cli->reader = NULL;
    cli->writer = NULL;
}


static bool __cli_initialized = false;

static void __cli_init(void *args) {
    if (__cli_initialized) return;
    __cli_initialized = true;
    
    pool_config_t pool_args = POOL_CONFIG();
#if OS_CAPS(CORE_ANSI)
    debug_name_set(&pool_args, "ansi_style_pool");
    pool_args.init_capacity = 4;
    pool_args.mem = mem;
    pool_args.item_type = (container_item_type_t){ .datatype = DATATYPE_OBJECT, .size_hint = sizeof(ansi_style_t) };
    pool_args.item_init.prealloc = true;
#if OS_CAPS(CORE_LOG)
    log_config_t log_config = LOG_CONFIG();
    log_config.threshold = LOG_NONE;
    pool_args.log_config = &log_config;
#endif
    pool_init(&__ansi_style_pool, &pool_args);
#endif

    debug_name_set(&pool_args, "cli_msg_pool");
    pool_args.item_type = (container_item_type_t){ .datatype = DATATYPE_OBJECT, .size_hint = sizeof(cli_msg_t) };
    pool_init(&__cli_msg_pool, &pool_args);

    debug_name_set(&pool_args, "cli_cmd_pool");
    pool_args.item_type = (container_item_type_t){ .datatype = DATATYPE_OBJECT, .size_hint = sizeof(cli_cmd_t) };
    pool_init(&__cli_cmd_pool, &pool_args);

#if OS_CAPS(CORE_LOG)
    iterator_t it;
    if_try(container_get_iterator(&__cli_cmd_pool.base, &it, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_ITEM_TYPE_ACTIVE, ITERATOR_DIR_FORWARD)) {
        while (iterator_next(&it)) {
            cli_cmd_t *cmd = it.current;

            if (cmd != NULL) {
                log_config_t cmd_log_config = LOG_CONFIG();
                cmd_log_config.get_tag = __cli_cmd_get_log_tag;
                component_log_init(&cmd->log, cmd, "cli_cmd", &cmd_log_config);
            } else {
                error(CODE_NULL_REF, "__cli_init: failed to get cmd from pool");
            }
        }
    } else {
        error(CODE_NULL_REF, "__cli_init: failed to get iterator from pool");
    }
#endif
    
    hashtable_config_t ht_cfg = HASHTABLE_CONFIG();
    ht_cfg.key_type = HASHTABLE_KEY_STR;
    hashtable_init(&__cli_cmd_reg, &ht_cfg);
    cli_cmd_register(&__help_cmd_info);
}

STARTUP_TASK(__cli_init, SET_PRIORITY(PRIORITY_MAX, -3), NULL);

#endif