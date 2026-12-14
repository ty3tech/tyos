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
    hashtable_config_t ht_cfg = HASHTABLE_CONFIG();
    ht_cfg.init_capacity = 4; // should be able to know this from the cmd_info
    ht_cfg.key_type = HASHTABLE_KEY_STR;
    return hashtable_init(&cmd->args, &ht_cfg);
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

                if_try(cli_cmd_parse(cmd, msg)) {
                    // TODO: chance to cancel auto_invoke here in the return value of the event?                         
                    event_emit(&self->on_cmd, self, cmd);
                } else {
                    error(CODE_PARSE_FAIL, "__cli_reader_process_queue: failed to parse cli_msg: %s", msg->name);
                    if (cmd->info == NULL) {
                        event_emit(&self->on_unknown_msg, self, msg);
                    } else {
                        event_emit(&self->on_invalid_cmd, self, cmd);
                    }
                    break;
                }

                if (self->auto_invoke_cmds) {
                    if (cmd->info->parse_cmd != NULL && cmd->info->invoke_cmd != NULL) {
                        if (cmd->info->impl_size <= __MAX_CMD_IMPL_SIZE_STACK) {
                            // TODO: use a stack buffer instead of heap for small impls?
                            byte_t tmp[cmd->info->impl_size + 4];
                            impl = (impl_t)tmp;
                        } else {
                            impl = mem->alloc0(cmd->info->impl_size);
                        }

                        if (impl == NULL) {
                            error(CODE_ALLOC_FAIL, "cli_reader: failed to allocate impl for %s", cmd->info->name);
                            break;
                        }

                        if_try(cmd->info->parse_cmd(cmd, impl)) {
                            cmd->impl = impl;
                            try(cmd->info->invoke_cmd(impl));
                        } else {
                            error(CODE_PARSE_FAIL, "__cli_reader_process_queue: failed to parse cmd: %s", cmd->info->name);
                            event_emit(&self->on_unknown_msg, self, msg);
                            break;
                        }
                    } else {
                        error(CODE_INVALID_STATE, "__cli_reader_process_queue: failed to invoke cmd: %s, parse_cmd or invoke_cmd not implemented", cmd->info->name);
                        break;
                    }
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
                    mem->free(impl);
                }
            } else {
                // if unsure, try to free it
                mem->try_free(impl);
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

static void __cli_reader_process_queue_callback(timed_func_t *timer) {
    if (timer->state != NULL) {
        cli_reader_t *self = (cli_reader_t*)timer->state;
        __cli_reader_process_queue(self);
    } else {
        error(CODE_NULL_REF, "__cli_reader_process_queue_callback: timer state is NULL");
    }
}

static len_t __cli_reader_read_available(cli_reader_t *self, bool enqueue_events) {
    len_t read = 0;
    byte_t c = 0;
    code_t result = CODE_SUCCESS;
    bool found_nl = false;
    bool found_cr = false;
    bool found_null = false;
    bool is_terminated = false;
    len_t start_len = self->writer.len;

    while (self->stream->can_read(self->stream)) {
        result = self->stream->read_byte(self->stream, &c);

        if (result == CODE_SUCCESS) {
            if (self->line_ending == CLI_LINE_ENDING_CR && c == '\r') {
                found_cr = true;
            } else if (self->line_ending == CLI_LINE_ENDING_LF && c == '\n') {
                found_nl = true;
            } else if (c == '\0') {
                found_null = true;
            }

            if (self->line_ending == CLI_LINE_ENDING_CR && found_cr) {
                is_terminated = true;
            } else if (self->line_ending == CLI_LINE_ENDING_LF && found_nl) {
                is_terminated = true;
            } else if (self->line_ending == CLI_LINE_ENDING_CRLF && (found_cr || found_nl)) {
                is_terminated = true;
            } else if (self->line_ending == CLI_LINE_ENDING_NULL && found_null) {
                is_terminated = true;
            }

            if (is_terminated) {
                bin_write_byte(&self->writer, 0);
                break;
            } else {
                bin_write_byte(&self->writer, &c);
            }
            read++;
        } else {
            break;
        }
    }

    // TODO: is this useful? if so can we find a way to fire it from the main loop instead of an irq?
    // event_emit(&self->on_receive, self, self->writer.data->buf + start_len);

    if (is_terminated) {
        // info("cli_reader: found end of line: %.*s", self->writer.len, self->writer.data->buf);
        if (self->auto_parse_cmds) {
            cli_msg_t *cmd = pool_take(&__cli_msg_pool);
            if (cmd == NULL) {
                return error(CODE_ALLOC_FAIL, "cli_reader: failed to allocate command");
            }
            if_try (cli_reader_parse_msg(self, self->writer.data->buf, cmd)) {
                queue_enqueue(&self->cmd_queue, cmd);
                if (enqueue_events) {
                    timed_func_reregister(self->timed_func.id, &self->timed_func);
                } else {
                    __cli_reader_process_queue(self);
                }
            } else {
                pool_return(&__cli_msg_pool, cmd);
            }
        } 
        // else if (self->on_receive.subscriber_count == 0) {
        //     warn("cli_reader: __cli_reader_stream_rx cmd received but no subscribers for on_receive or on_cmd");
        // }
        bin_writer_reset(&self->writer, 0);
    } else {
        // info("rx parial cmd: %.*s", self->writer.len, self->writer.data->buf);
    }

    return read;
}

vlen_t cli_reader_read(cli_reader_t *self, void *dest, len_t len) {
    // TODO: alternative, manual way to read the cli from a main loop instead of an irq?
    return 0;
}

static void __cli_reader_stream_rx_handler(event_args_t *eargs) {
    cli_reader_t *self = (cli_reader_t*)eargs->state;
    __cli_reader_read_available(self, true);
}

static code_t __find_arg_info(cli_cmd_t *cmd, const char *long_name, const char *short_name, cli_cmd_arg_info_t **out_arg_info) {
    validate(cmd != NULL);
    validate(cmd->info != NULL);
    validate(long_name != NULL || short_name != NULL);
    validate(cmd->info->args != NULL || cmd->info->arg_count == 0);

    for (int i = 0; i < cmd->info->arg_count; i++) {
        if ((long_name != NULL && strncmp(cmd->info->args[i].long_name, long_name, CLI_ARG_MAX_LEN) == 0) ||
            (short_name != NULL && strncmp(cmd->info->args[i].short_name, short_name, CLI_ARG_MAX_LEN) == 0)) {
            if (out_arg_info != NULL) {
                *out_arg_info = &cmd->info->args[i];
                return CODE_SUCCESS;
            }
        }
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
        return error(CODE_NOT_FOUND, "cli_cmd_get_str_req: failed to find required arg %s or %s", long_name, short_name);
    }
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
    code_t result = cli_cmd_get_arg(cmd, long_name, short_name, (void **)&out_value);
    if (!SUCCESS) {
        *out_value = def_value;
    }
    return result;
}

code_t cli_cmd_get_float(cli_cmd_t *cmd, const char *long_name, const char *short_name, float *out_value, float def_value) {
    code_t result = cli_cmd_get_arg(cmd, long_name, short_name, (void **)&out_value);
    if (!SUCCESS) {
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
                    return error(CODE_PARSE_FAIL, "cli_reader: found long option '%s' but never found value for previous arg %s", msg->args[i], arg_name);
                }
                
                arg_name = msg->args[i];
                try_fail(__find_arg_info(cmd, arg_name, NULL, &arg_info));
            // short option arg name / flag
            } else if (arg_len > 1 && msg->args[i][0] == '-') {
                if (arg_name != NULL) {
                    return error(CODE_PARSE_FAIL, "cli_reader: found short option '%s' but never found value for previous arg %s", msg->args[i], arg_name);
                }

                arg_name = msg->args[i];
                try_fail(__find_arg_info(cmd, NULL, arg_name, &arg_info));
                
                // args are keyed by their long name, so we need to set the arg_name to the long name
                arg_name = (char *)arg_info->long_name;
                // cmd->flags = mem->realloc(cmd->flags, sizeof(char *) * (cmd->flag_count + 1));
                // cmd->flags[cmd->flag_count] = msg->args[i];
                // cmd->flag_count++;
            // standard arg name or value
            } else {
                try_fail(__find_arg_info(cmd, msg->args[i], NULL, &arg_info));
            }

            if (arg_info == NULL) {
                // either a bad arg, or a positional value
                for (int j = 0; j < cmd->info->arg_count; j++) {
                    if (has_flags(cmd->info->args[j].flags, CLI_ARG_FLAG_POSITIONAL)) {
                        arg_pos_index++;
                        if (arg_pos_index >= arg_pos_count) {
                            return error(CODE_PARSE_FAIL, "cli_reader: found positional arg '%s' but no matching arg info", msg->args[i]);
                        }
                        arg_info = &cmd->info->args[j];
                        arg_value = msg->args[i];
                        break;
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
                    return error(CODE_PARSE_FAIL, "cli_reader: found arg '%s' but failed to parse value '%s'", arg_info->long_name, arg_value);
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

    // validate parsed cmd
    for (int i = 0; i < cmd->info->arg_count; i++) {
        if (has_flags(cmd->info->args[i].flags, CLI_ARG_FLAG_REQUIRED)) {
            if (hashtable_get(&cmd->args, (void *)cmd->info->args[i].long_name) == NULL) {
                return error(CODE_PARSE_FAIL, "cli_reader: required arg %s not found", cmd->info->args[i].long_name);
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
        mem->free(out_cmd->name);
        out_cmd->name = NULL;
    }
    if (out_cmd->args != NULL) {
        warn("cli_reader: command args already set, overwriting");
        for (int i = 0; i < out_cmd->arg_count; i++) {
            mem->free(out_cmd->args[i]);
        }
        mem->free(out_cmd->args);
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
        out_cmd->name = (char *)mem->alloc(cmd_len + 1);
        strncpy(out_cmd->name, cmd_start, cmd_len);
        out_cmd->name[cmd_len] = '\0';
    }

    // // Parse the arguments
    p = cmd_end;
    while (*p != '\0' || arg_start != NULL) {
        if (arg_start == NULL && !is_space(*p)) {
            if (*p == '"') {
                in_quotes = true;
                arg_start = p + 1;
            } else {
                arg_start = p;
            }
        } else if (arg_start != NULL && ((in_quotes && *p == '"') || (!in_quotes && is_space(*p)) || *(p + 1) == '\0' || *(p + 1) == '\n')) {
            arg_end = (in_quotes && *p == '"') ? p : (is_space(*p) ? p : p + 1);
            len_t arg_len = arg_end - arg_start;
            if (arg_len > CLI_ARG_MAX_LEN) {
                return error(CODE_INVALID_PARAM, "cli_reader: arg: '%.*s' too long", arg_len, cmd_start);
            }
            arg = (char *)mem->alloc(arg_len + 1);
            strncpy(arg, arg_start, arg_len);
            arg[arg_len] = '\0';

            // Add the argument to the output command structure
            out_cmd->args = (char **)mem->realloc(out_cmd->args, sizeof(char *) * (out_cmd->arg_count + 1));
            out_cmd->args[out_cmd->arg_count] = arg;
            out_cmd->arg_count++;

            arg_start = NULL;
            in_quotes = false;
        }
        p++;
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

code_t cli_reader_update(cli_reader_t *self) {
    validate(self != NULL);
    validate(self->stream != NULL);
    validate(self->stream->can_read != NULL && self->stream->can_read(self->stream));

    if (self->stream->can_read(self->stream)) {
        __cli_reader_read_available(self, false);
    }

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

    timed_func_init(&self->timed_func, TIMED_TRIGGER_DELAY, TIMED_ARGS_TICKS(1), TIMED_REPEAT_NONE, TIMED_ARGS_NONE, __cli_reader_process_queue_callback, self);

    queue_config_t queue_cfg = QUEUE_CONFIG();
    queue_cfg.auto_expand = true;
    queue_cfg.init_capacity = 4;
    try_fail(queue_init(&self->cmd_queue, &queue_cfg));
    
    blob_init(&self->buf, NULL, CLI_READER_BUF_SIZE, false);
    bin_writer_init(&self->writer, self->buf.ibuf, 0, DATABOUNDS_EXPAND);
    bin_reader_init(&self->reader, self->buf.ibuf, 0, DATABOUNDS_EXPAND);

    if (config->use_irq) {
        event_manager_subscribe(&input_stream->events, &STREAM_EVENT_RX, __cli_reader_stream_rx_handler, self);
    }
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

    if (self->stream != NULL) {
        event_manager_unsubscribe(&self->stream->events, &STREAM_EVENT_RX, __cli_reader_stream_rx_handler);
        stream_release(self->stream, self);
        stream_dispose(self->stream);
        self->stream = NULL;
    }
}





void cli_msg_dispose(cli_msg_t *cmd) {
    if (cmd->name != NULL) {
        mem->free(cmd->name);
    }

    if (cmd->args != NULL) {
        for (int i = 0; i < cmd->arg_count; i++) {
            if (cmd->args[i] != NULL) {
                mem->free(cmd->args[i]);
            }
        }
        mem->free(cmd->args);
    }
    cmd->name = NULL;
    cmd->args = NULL;
    cmd->arg_count = 0;
}

void cli_cmd_dispose(cli_cmd_t *cmd) {
    if (cmd == NULL) return;

    hashtable_clear(&cmd->args, true);

    if (cmd->impl != NULL) {
        mem->try_free(cmd->impl);
    }
    cmd->impl = NULL;
    cmd->cli = NULL;
    cmd->info = NULL;
}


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





/*************************
 ** CLI Table Functions **
 *************************/
code_t cli_table_init(cli_table_t *self, cli_t *cli, slen_t row_count, slen_t col_count, len_t text_len, char *data) {
    validate_not_null(self, cli);
    validatecsf(row_count > 0 && col_count > 0 && text_len > 0, CODE_INVALID_SIZE, "cli_table_init: invalid table size: row_count=%d, col_count=%d, text_len=%d", row_count, col_count, text_len);

    if (data == NULL) {
        data = mem->alloc(row_count * col_count * text_len);
        validate_alloc(data);
    }

    self->data = data;
    self->cli = cli;
    self->row_count = row_count;
    self->col_count = col_count;
    self->text_len = text_len;
    return CODE_SUCCESS;
}

code_t cli_table_write_cell(cli_table_t *self, slen_t row, slen_t col, const char *text, ansi_style_t *style) {
    validate_not_null(self, text);
    validatecsf(row >= 0 && row < self->row_count, CODE_INDEX_OUT_OF_RANGE, "cli_table_write_cell: invalid row index: %d", row);
    validatecsf(col >= 0 && col < self->col_count, CODE_INDEX_OUT_OF_RANGE, "cli_table_write_cell: invalid col index: %d", col);

    char *cell = self->data + (row * self->col_count * self->text_len + col * self->text_len);
    size_t style_pre_len = 0;
    size_t style_post_len = 0;
    size_t text_len = strlen(text);
    char *style_revert_buf = NULL;

    if (text_len < self->text_len) {
        if (style != NULL && style->mode != NULL) {
            style_pre_len = strlen(style->buf);
            if (style_pre_len > 0) {
                if (style_pre_len >= self->text_len) {
                    warn("cli_table_write_cell: style too long for cell, style will be ignored: style_pre_len=%zu, cell_len=%zu", style_pre_len, self->text_len);
                    style_pre_len = 0;
                } else {
                    char rb[16];
                    try_fail(ansi_style_create_revert(style, rb));
                    style_revert_buf = rb;
                    style_post_len = strlen(style_revert_buf);
                }
            }
        }
    } else {
        warn("cli_table_write_cell: text too long for cell, will be truncated: text_len=%zu, style_pre_len=%zu, style_post_len=%zu, cell_len=%zu", text_len, style_pre_len, style_post_len, self->text_len);
        text_len = self->text_len;
    }

    if (text_len + style_pre_len + style_post_len > self->text_len) {
        warn("cli_table_write_cell: style too long for cell, style will be ignored: style_pre_len=%zu, cell_len=%zu", style_pre_len, self->text_len);
        style_pre_len = 0;
        style_post_len = 0;
        style_revert_buf = NULL;
    } 
    
    if (style_pre_len > 0) {
        cell = MEMCCPY(cell, style->buf, '\0', self->text_len) - 1;
    }

    cell = MEMCCPY(cell, text, '\0', self->text_len - style_pre_len) - 1;

    if (style_post_len > 0) {
        cell = MEMCCPY(cell, style_revert_buf, '\0', self->text_len - style_pre_len - text_len) - 1;
    }
    
    return CODE_SUCCESS;
}

code_t cli_table_write_row(cli_table_t *self, slen_t row, const char **text, ansi_style_t *style) {
    validate_not_null(self, text);
    validatecsf(row >= 0 && row < self->row_count, CODE_INDEX_OUT_OF_RANGE, "cli_table_write_row: invalid row index: %d", row);

    for (slen_t col = 0; col < self->col_count; col++) {
        cli_table_write_cell(self, row, col, text[col], style);
    }
    return CODE_SUCCESS;
}

code_t cli_table_write_col(cli_table_t *self, slen_t col, const char **text, ansi_style_t *style) {
    validate_not_null(self, text);
    validatecsf(col >= 0 && col < self->col_count, CODE_INDEX_OUT_OF_RANGE, "cli_table_write_col: invalid col index: %d", col);

    for (slen_t row = 0; row < self->row_count; row++) {
        cli_table_write_cell(self, row, col, text[row], style);
    }
    return CODE_SUCCESS;
}

code_t cli_table_row_parse(cli_table_t *self, slen_t row, ansi_style_t *style, char delimiter, const char *text) {
    validate_not_null(self, text);
    validatecsf(row >= 0 && row < self->row_count, CODE_INDEX_OUT_OF_RANGE, "cli_table_row_parse: invalid row index: %d", row);

    slen_t col = 0;
    const char *start = text;
    const char *end = text;
    while (*end != '\0' && col < self->col_count) {
        if (*end == delimiter) {
            char cell_text[self->text_len];
            int len = end - start;
            if (len >= self->text_len) {
                // rewind to the last valid UTF-8 character within the limit
                // there should be no ansi style applied within the cell text yet,
                // so we can safely use utf8_display_length to find the last valid character.
                utf8_display_length(start, self->text_len, &len);
            }
            MEMCPY(cell_text, start, len);
            cell_text[len] = '\0';
            cli_table_write_cell(self, row, col, cell_text, style);
            col++;
            start = end + 1;
        }
        end++;
    }
    if (col < self->col_count) {
        char cell_text[self->text_len];
        slen_t len = end - start;
        if (len >= self->text_len) {
            len = self->text_len - 1;
        }
        MEMCPY(cell_text, start, len);
        cell_text[len] = '\0';
        cli_table_write_cell(self, row, col, cell_text, style);
    }

    return CODE_SUCCESS;
}

code_t cli_table_row_parsev(cli_table_t *self, slen_t row, ansi_style_t *style, char delimiter, const char *format, va_list args) {
    char buffer[self->text_len * self->col_count];
    if (vsnprintf(buffer, self->text_len * self->col_count, format, args) < 0) {
        return CODE_INVALID_PARAM;
    }
    return cli_table_row_parse(self, row, style, delimiter, buffer);
}

code_t cli_table_row_parsef(cli_table_t *self, slen_t row, ansi_style_t *style, char delimiter, const char *format, ...) {
    va_list args;
    va_start(args, format);
    code_t result = cli_table_row_parsev(self, row, style, delimiter, format, args);
    va_end(args);
    return result;
}


typedef enum {
    __PRINT_FLAG_NONE = 0,
    __PRINT_FLAG_TEXT = 1 << 0,
    __PRINT_FLAG_BORDER = 1 << 1,
    __PRINT_FLAG_ROW_SEP = 1 << 2,
    __PRINT_FLAG_COL_SEP = 1 << 3,
    __PRINT_FLAG_CONN_LEFT = 1 << 4,
    __PRINT_FLAG_CONN_RIGHT = 1 << 5,
    __PRINT_FLAG_CONN_TOP = 1 << 6,
    __PRINT_FLAG_CONN_BOTTOM = 1 << 7,
    __PRINT_FLAG_VBORDER = __PRINT_FLAG_BORDER | __PRINT_FLAG_CONN_TOP | __PRINT_FLAG_CONN_BOTTOM,
    __PRINT_FLAG_HBORDER = __PRINT_FLAG_BORDER | __PRINT_FLAG_CONN_LEFT | __PRINT_FLAG_CONN_RIGHT,
    __PRINT_FLAG_CORNER_TL = __PRINT_FLAG_BORDER | __PRINT_FLAG_CONN_BOTTOM | __PRINT_FLAG_CONN_RIGHT,
    __PRINT_FLAG_CORNER_TR = __PRINT_FLAG_BORDER | __PRINT_FLAG_CONN_BOTTOM | __PRINT_FLAG_CONN_LEFT,
    __PRINT_FLAG_CORNER_BL = __PRINT_FLAG_BORDER | __PRINT_FLAG_CONN_TOP | __PRINT_FLAG_CONN_RIGHT,
    __PRINT_FLAG_CORNER_BR = __PRINT_FLAG_BORDER | __PRINT_FLAG_CONN_TOP | __PRINT_FLAG_CONN_LEFT,
    __PRINT_FLAG_INTERSECT = __PRINT_FLAG_CONN_TOP | __PRINT_FLAG_CONN_BOTTOM | __PRINT_FLAG_CONN_LEFT | __PRINT_FLAG_CONN_RIGHT
} __print_flags_t;

static char *__get_print_char(cli_table_t *table, cli_table_print_config_t *config, cli_table_style_t *style, __print_flags_t flags) {
    if (flags == __PRINT_FLAG_NONE) {
        return _FIRST_(style->empty_char, " ");
    } else if (has_any_flags(flags, __PRINT_FLAG_ROW_SEP | __PRINT_FLAG_COL_SEP) &&
        has_all_flags(flags, __PRINT_FLAG_INTERSECT)) {
        return _FIRST_(style->cell_intersect, style->row_sep_char, style->col_sep_char, style->empty_char);
    } else if (has_flag(flags, __PRINT_FLAG_COL_SEP)) {
        return _FIRST_(style->col_sep_char, style->border_v, style->empty_char);
    } else if (has_flag(flags, __PRINT_FLAG_ROW_SEP)) {
        return _FIRST_(style->row_sep_char, style->border_h, style->empty_char);
    } else if (has_flag(flags, __PRINT_FLAG_BORDER)) {
        if (has_all_flags(flags, __PRINT_FLAG_CONN_LEFT | __PRINT_FLAG_CONN_RIGHT)) {
            // horizontal border
            if (has_flag(flags, __PRINT_FLAG_CONN_TOP)) {
                return _FIRST_(style->border_ht, style->border_h, style->empty_char);
            } else if (has_flag(flags, __PRINT_FLAG_CONN_BOTTOM)) {
                return _FIRST_(style->border_hb, style->border_h, style->empty_char);
            } else {
                return _FIRST_(style->border_h, style->col_sep_char, style->empty_char);
            }
        } else if (has_all_flags(flags, __PRINT_FLAG_CONN_TOP | __PRINT_FLAG_CONN_BOTTOM)) {
            // horizontal border
            if (has_flag(flags, __PRINT_FLAG_CONN_LEFT)) {
                return _FIRST_(style->border_vl, style->border_v, style->empty_char);
            } else if (has_flag(flags, __PRINT_FLAG_CONN_RIGHT)) {
                return _FIRST_(style->border_vr, style->border_v, style->empty_char);
            } else {
                return _FIRST_(style->border_v, style->row_sep_char, style->empty_char);
            }
        } else if (has_all_flags(flags, __PRINT_FLAG_CONN_BOTTOM | __PRINT_FLAG_CONN_LEFT)) {
            // top-right corner
            return _FIRST_(style->border_tr, style->border_h, style->empty_char);
        } else if (has_all_flags(flags, __PRINT_FLAG_CONN_BOTTOM | __PRINT_FLAG_CONN_RIGHT)) {
            // top-left corner
            return _FIRST_(style->border_tl, style->border_h, style->empty_char);
        } else if (has_all_flags(flags, __PRINT_FLAG_CONN_TOP | __PRINT_FLAG_CONN_LEFT)) {
            // bottom-right corner
            return _FIRST_(style->border_br, style->border_h, style->empty_char);
        } else if (has_all_flags(flags, __PRINT_FLAG_CONN_TOP | __PRINT_FLAG_CONN_RIGHT)) {
            // bottom-left corner
            return _FIRST_(style->border_bl, style->border_h, style->empty_char);
        } else {
            error(CODE_INVALID_PARAM, "cli_table_print: unsupported border configuration: %d", flags);
        }
    }

    return style->empty_char;
}

static code_t __print_char(cli_table_t *table, cli_table_print_config_t *config, cli_table_style_t *style,
    __print_flags_t flags,  char def_char) {
    char *cell_char = __get_print_char(table, config, style, flags);
    if (cell_char == NULL) {
        cell_char = &def_char;
    }

    if (*cell_char != CHAR_EMPTY) {
        try_fail(cli_put(table->cli, cell_char, strlen(cell_char)));
    }

    return CODE_SUCCESS;
}


static code_t __print_hline(cli_table_t *self, cli_table_print_config_t *config, cli_table_style_t *style, 
    slen_t irow, slen_t ry, len_t table_width, len_t col_width[]) {

    if (irow == 0 && style->border_h == NULL) {
        // if the top border is not defined, we skip drawing the horizontal line for the first row
        return CODE_NO_CHANGE;
    } else if (irow == self->row_count - 1 && ry > 0 && style->border_h == NULL) {
        // if the bottom border is not defined, we skip drawing the horizontal line for the last row
        return CODE_NO_CHANGE;
    } else if (style->row_sep_char == NULL) {
        // if the row separator is not defined, we skip drawing the horizontal line for the row
        return CODE_NO_CHANGE;
    }

    len_t x = 0;

    /*  if vertical borders are defined, determine the starting character for the horizontal line 
        for the first column, this would be the leftmost vertical border character, which could be 
        a corner character if it's the top-left or bottom-left corner of the table.
    */
    if (style->border_v != NULL) {
        if (ry == 0) {
            // line before row starts. for the first row this may be the top border of the table,
            // for other rows it would be the row separator above the current/upcoming row.
            if (irow == 0) {
                try_fail(__print_char(self, config, style, __PRINT_FLAG_CORNER_TL, CHAR_EMPTY));
            } else if (irow >= self->row_count) {
                // bottom border of the table, after the final row
                try_fail(__print_char(self, config, style, __PRINT_FLAG_CORNER_BL, CHAR_EMPTY));
            } else {
                // vertical border with connection to a row sep on the right
                try_fail(__print_char(self, config, style, __PRINT_FLAG_VBORDER | __PRINT_FLAG_CONN_RIGHT, CHAR_EMPTY));
            }
        } else {
            // line after the row, this should only be called after the final row to draw the bottom border of the table.
            if (irow == self->row_count - 1) {
                // this would be the bottom border of the table.
                try_fail(__print_char(self, config, style, __PRINT_FLAG_CORNER_BL, CHAR_EMPTY));
            } else {
                return error(CODE_INVALID_PARAM, "cli_table_print: unsupported row index/position for horizontal line: %d at y=%d", irow, ry);
            }
        }
        x++;
    }


    for (slen_t icol = 0; icol < self->col_count; icol++) {
        // width of the current column including any x-padding, excluding borders/separators
        len_t cw = col_width[icol];

        // determine the first character for the horizontal line within the cell
        // for the first column, this should already be handled above
        // all other columns may need to determine the intersect character based on the row position and column index
        if (icol > 0) {
            if (irow == 0) {
                // for the first row, the intersect at the start of the cell should connect to the top border
                
                try_fail(__print_char(self, config, style, __PRINT_FLAG_HBORDER | __PRINT_FLAG_CONN_BOTTOM, CHAR_EMPTY));
                x++;
            } else if (irow == self->row_count - 1 && ry > 0 && style->border_h != NULL) {
                // for the last row, the intersect at the start of the cell should connect to the bottom border
                try_fail(__print_char(self, config, style, __PRINT_FLAG_HBORDER | __PRINT_FLAG_CONN_TOP, CHAR_EMPTY));
                x++;
            } else if (irow > 0 && irow < self->row_count - 1 && style->row_sep_char != NULL) {
                // for all other rows, the intersect at the start of the cell should connect to the row separator above and below
                if (icol > 0) {
                    // try and create an intersect at the start of all cells after the first
                    try_fail(__print_char(self, config, style, __PRINT_FLAG_ROW_SEP | __PRINT_FLAG_INTERSECT, CHAR_EMPTY));
                    x++;
                }
            }
        }
        

        for (len_t cx = 0; cx < cw; cx++) {
            if (irow == 0 || irow == self->row_count - 1) {
                // for the first and last row, fill with horizontal border
                try_fail(__print_char(self, config, style, __PRINT_FLAG_HBORDER | __PRINT_FLAG_CONN_LEFT | __PRINT_FLAG_CONN_RIGHT, CHAR_EMPTY));
            } else {
                // for all other rows, fill with horizontal row separator
                try_fail(__print_char(self, config, style, __PRINT_FLAG_ROW_SEP | __PRINT_FLAG_CONN_LEFT | __PRINT_FLAG_CONN_RIGHT, CHAR_EMPTY));
            }
            x++;
        }
    }

    // if we are on the final column and vertical borders are defined, determine the final 
    // character for the horizontal line within the cell.
    // for all other columns, the appropriate intersect character should be printed 
    // at the beginning of the next column, so we don't need to print anything here.
    if (style->border_v != NULL) {
        // for the last column, determine the appropriate corner or vertical connection based on the row position
        if (irow == 0) {
            // for the first row, the final character should connect down to the vertical border
            try_fail(__print_char(self, config, style, __PRINT_FLAG_CORNER_TR, CHAR_EMPTY));
        } else if (irow == self->row_count - 1) {
            // for the last row, the final character should connect up to the vertical border
            try_fail(__print_char(self, config, style, __PRINT_FLAG_CORNER_BR, CHAR_EMPTY));
        } else {
            // for all other rows, the final character should connect to the row separator above and below
            try_fail(__print_char(self, config, style, __PRINT_FLAG_VBORDER | __PRINT_FLAG_CONN_LEFT, CHAR_EMPTY));
        }
        x++;
    }

    // /* determine the ending character for the horizontal line */
    // if (ry == 0) {
    //     // line before row starts. for the first row this may be the top border of the table,
    //     // for other rows it would be the row separator above the current/upcoming row.
    //     if (irow == 0) {
    //         try_fail(__print_char(self, config, style, __PRINT_FLAG_CORNER_TR));
    //     } else if (irow >= self->row_count) {
    //         // bottom border of the table, after the final row
    //         try_fail(__print_char(self, config, style, __PRINT_FLAG_CORNER_BR));
    //     } else {
    //         // vertical border with connection to a row sep on the right
    //         try_fail(__print_char(self, config, style, __PRINT_FLAG_VBORDER | __PRINT_FLAG_CONN_LEFT));
    //     }
    // } else {
    //     // line after the row, this should only be called after the final row to draw the bottom border of the table.
    //     if (irow == self->row_count - 1) {
    //         // this would be the bottom border of the table.
    //         // this would be the bottom border of the table.
    //         try_fail(__print_char(self, config, style, __PRINT_FLAG_CORNER_BR));
    //     } else {
    //         return error(CODE_INVALID_PARAM, "cli_table_print: unsupported row index/position for horizontal line: %d at y=%d", irow, ry);
    //     }
    // }

    // x++;

    if (x != table_width) {
        warn("__print_hline: row width mismatch: expected %d, printed %d", table_width, x);
    }
    
    try_fail(cli_newline(self->cli->writer, false));
    return CODE_SUCCESS;
}

// Get the content of a cell for a specific row and column, taking into account padding, alignment, and text wrapping.
// fills the out buffer with the content of the cell, including padding and alignment, and returns the number
// of BYTES written to the out buffer, which may be larger than the number of display characters.
int __get_cell_content(cli_table_t *self, cli_table_print_config_t *config, cli_table_style_t *style, 
    slen_t irow, slen_t icol, len_t cw, slen_t ry, slen_t rh, len_t clen, char *out) {
    int result = 0;
    // padded width of the cell including horizontal padding
    len_t pw = cw + (config->cell_pad_x * 2);
    if (ry < config->cell_pad_y || ry >= rh + config->cell_pad_y) {
        // fill with padding characters
        for (; result < pw; result++) {
            out[result] = ' ';
        }
    } else {
        cli_table_valign_t valign = CLI_TABLE_VALIGN_DEFAULT;
        if (config->row_align != NULL)
            valign = config->row_align[irow];
        divmodu32_result_t divmod = divmodu32(clen, config->text_wrap_len);
        slen_t tr = 0;
        slen_t empty_lines = rh - (config->cell_pad_y * 2) - (divmod.quotient + (divmod.remainder > 0 ? 1 : 0));

        if (valign == CLI_TABLE_VALIGN_TOP) {
            if (ry > divmod.quotient + (divmod.remainder > 0 ? 1 : 0) + config->cell_pad_y - 1) {
                // fill with padding characters for rows beyond the text wrap, this means that this
                // cell is not the tallest cell in the row and needs to be padded with empty lines
                for (; result < pw; result++) {
                    out[result] = ' ';
                }
                return result;
            } else {
                tr = ry - config->cell_pad_y;
            }
        } else if (valign == CLI_TABLE_VALIGN_BOTTOM) {
            if (ry < config->cell_pad_y + empty_lines) {
                // fill with padding characters for rows before the text wrap, this means that this
                // cell is not the tallest cell in the row and needs to be padded with empty lines
                for (; result < pw; result++) {
                    out[result] = ' ';
                }
                return result;
            } else {
                tr = ry - (config->cell_pad_y + empty_lines);
            }
        } else if (valign == CLI_TABLE_VALIGN_MIDDLE) {
            slen_t top_padding = empty_lines / 2 + config->cell_pad_y;
            slen_t bottom_padding = empty_lines - empty_lines / 2 + config->cell_pad_y;
            if (ry < top_padding || ry >= rh - bottom_padding) {
                for (; result < pw; result++) {
                    out[result] = ' ';
                }
                return result;
            } else {
                tr = ry - top_padding;
            }
        }

        // if we've reached this point, it should mean the current row is within the text wrap area 
        // and should be rendered normally. tr should indicate which line of the text wrap we are currently rendering.
        // if text_wrap_len == 0 it is disabled, so use the cell width as the wrap length
        char text_row[(config->text_wrap_len > 0 ? config->text_wrap_len : cw) * 4];
        int extracted = cli_extract(text_row, self->data + (irow * self->col_count + icol) * self->text_len, tr * config->text_wrap_len, config->text_wrap_len);
        if (extracted <= 0) {
            return error(extracted < 0 ? extracted : CODE_INVALID_SIZE, "Failed to extract UTF-8 substring at row %d, col %d, tr %d", irow, icol, tr);
        }

        cli_table_halign_t halign = CLI_TABLE_HALIGN_DEFAULT;
        if (config->col_align != NULL) 
            halign = config->col_align[icol];
        
        // calculate the difference between the cell width and the extracted text length
        slen_t diff = cw - extracted;
        divmodu32_result_t xp = divmodu32(diff, 2);

        for (slen_t pi = 0; pi < config->cell_pad_x; pi++) {
            out[pi++] = ' ';
            result++;
        }

        if (halign == CLI_TABLE_HALIGN_RIGHT) {
            // add spaces for right alignment before the text
            for (slen_t ai = 0; ai < cw - extracted; ai++) {
                out[ai++] = ' ';
                result++;
            }
        } else if (halign == CLI_TABLE_HALIGN_CENTER) {
            for (slen_t ai = 0; ai < xp.quotient; ai++) {
                out[ai++] = ' ';
                result++;
            }
        }

        // current text-index (per display char) within the text_row buffer excluding any padding etc.
        slen_t ti;
        // current byte-index within the io buffers, each char can be 1-4 bytes in UTF-8
        len_t bi = 0;
        // finally, copy the extracted text into the output buffer
        for (ti = 0; ti < extracted; ti++) {
            int read = utf8_read_char(text_row + bi, (char32_t *)(out + bi));
            if (read < 0) {
                return error(read, "Failed to read UTF-8 character at row %d, col %d, tr %d", irow, icol, tr);
            }
            bi += read;
            result += read;
        }

        // add spaces for left/center alignment after the text if necessary
        if (halign != CLI_TABLE_HALIGN_RIGHT) {
            for (; ti < cw; ti++) {
                out[ti] = ' ';
                result++;
            }
        }
    }

    return result;
}

code_t cli_table_print(cli_table_t *self, cli_table_print_config_t *config) {
    validate_not_null(self);

    if (config == NULL) {
        config = &(cli_table_print_config_t){0};
    }
    cli_table_style_t *style = config->style;
    if (style == NULL) {
        style = &CLI_TABLE_STYLE();
    }

    cli_table_style_t *hstyle = config->header_style;
    if (hstyle == NULL) {
        hstyle = style;
    }

    len_t col_width[self->col_count] = {};
    len_t row_height[self->row_count] = {};
    len_t cell_len[self->row_count * self->col_count];

    for (slen_t row = 0; row < self->row_count; row++) {
        row_height[row] = 1;
        for (slen_t col = 0; col < self->col_count; col++) {
            char *cell = self->data + (row * self->col_count + col) * self->text_len;
            len_t clen = cli_display_length(cell, self->text_len, NULL) + config->cell_pad_x * 2;
            cell_len[row * self->col_count + col] = clen;
            if (clen > col_width[col]) {
                if (config->text_wrap_len > 0 && clen > config->text_wrap_len) {
                    clen = config->text_wrap_len;

                    divmodu32_result_t divmod = divmodu32(clen, config->text_wrap_len);
                    row_height[row] = MAX(row_height[row], divmod.quotient + (divmod.remainder > 0 ? 1 : 0)) + config->cell_pad_y * 2;
                }
                col_width[col] = clen;
            }
        }
    }

    len_t table_width = 0;
    for (slen_t col = 0; col < self->col_count; col++) {
        table_width += col_width[col]; 

        if (col > 0 && style->col_sep_char > 0) {
            table_width += 1; // account for the column separator character
        }
    }
    if (style->border_v > 0) {
        table_width += 2; // account for the border characters on left/right
    }

    len_t table_height = 0;
    for (slen_t row = 0; row < self->row_count; row++) {
        table_height += row_height[row];

        if (row > 0 && style->row_sep_char > 0) {
            table_height += 1; // account for the row separator character
        }
    }
    if (style->border_h > 0) {
        table_height += 2; // account for the border characters on top/bottom
    }


    // begin rendering the table in two loops, first over rows and then over columns within each row
    // calculating the starting positions and dimensions for each row and column within the table
    // irow and icol are the current row and column indices being rendered, whereas x and y are the 
    // current positions within the table's width and height respectively (i.e. pixel coordinates)
    slen_t irow = 0;
    slen_t icol = 0;
    __print_flags_t flags = __PRINT_FLAG_NONE;
    
    // ystart is the starting y position for the current row within the table, including any borders or separators
    len_t ystart = 0;
    // height of the row including padding but not borders or separators
    len_t h = row_height[irow];
    // text height within the cell, excluding padding
    len_t th = h - (config->cell_pad_y * 2);
    icol = 0;

    if (style->border_h != NULL && (irow == 0 || irow == self->row_count - 1)) {
        // add extra height for the top or bottom border row
        h++;
    }
    if (style->row_sep_char != NULL && irow > 0) {
        // add extra height for the row separator on all except the first row
        // this means we count the row separator as the first line of the row's height
        h++;
    }

    slen_t x = 0;
    // buffer to hold the content of the current cell row, including padding and alignment, in UTF-8 bytes
    char cell_content[(self->text_len + (config->cell_pad_x * 2)) * 4];

    for (slen_t irow = 0; irow < self->row_count; irow++) {
        slen_t ry = 0;
        slen_t rh = row_height[irow];
        cli_table_style_t *s = irow == 0 ? hstyle : style;

        // ensure we at least have a horizontal border character for the top row, 
        // or a row separator character for other rows, else we skip hline drawing
        if ((irow == 0 && s->border_h != NULL) || (s->row_sep_char != NULL)) {
            // print the horizontal border for the top row
            try_fail(__print_hline(self, config, s, irow, ry, table_width, col_width));
        }

        /* BEGIN CELL CONTENT RENDERING */
        if (s->border_v != NULL) {
            // print the vertical border for the current row
            try_fail(__print_char(self, config, s, __PRINT_FLAG_VBORDER, CHAR_EMPTY ));
            x++;
        }

        for (slen_t icol = 0; icol < self->col_count; icol++) {
            len_t cw = col_width[icol];

            if (icol > 0 && s->col_sep_char != NULL) {
                // print the column separator for all except the first column
                try_fail(__print_char(self, config, s, __PRINT_FLAG_COL_SEP, CHAR_SPACE));
                x++;
            }
            
            int content_len = __get_cell_content(self, config, s, irow, icol, cw, ry, rh, cell_len[irow * self->col_count + icol], cell_content);

            if (content_len <= 0) {
                return error((code_t)content_len, "Failed to get cell content for row %d, column %d, ry %d", irow, icol, ry);
            }

            // null-terminate the cell content for safety
            cell_content[content_len] = CHAR_NEWLINE;
            cell_content[content_len + 1] = CHAR_TERM;
            try_fail(cli_put(self->cli, cell_content, content_len));
            
            if (icol == self->col_count - 1 && s->border_v != NULL) {
                // print the vertical border for the last column
                try_fail(__print_char(self, config, s, __PRINT_FLAG_VBORDER, CHAR_EMPTY));
                x++;
            }
        }

        if (irow == self->row_count - 1 && ry == (rh - 1) && s->border_h != NULL) {
            // print the horizontal border for the bottom row
            try_fail(__print_hline(self, config, s, irow, ry, table_width, col_width));
        }

        ry++;
    }
    
    return CODE_SUCCESS;
    
    // for (len_t y = 0; y < table_height; y++) {
    //     if (y > ystart + h) {
    //         //end of the current row
    //         irow++;
    //         if (irow < self->row_count) {
    //             ystart = 0;
    //             h = row_height[irow];
    //             // adjust the starting y position and height to account for the row separators
    //             // and borders so we are only measuring padding and text within the cells
    //             if (style->border_h != NULL && (irow == 0 || irow == self->row_count - 1)) {
    //                 h++;
    //                 ystart++;
    //                 flags |= __PRINT_FLAG_BORDER;
    //             }
    //             if (style->row_sep_char != NULL && irow > 0) {
    //                 // this should only happen on row boundaries after the first row
    //                 h++;
    //                 ystart++;
    //                 flags |= __PRINT_FLAG_ROW_SEP;
    //             }
    //         }
    //     }
        
    //     // starting x position for the current cell within the table row
    //     len_t xstart = 0;
    //     // width of the column, including padding but not borders or separators
    //     len_t w = col_width[icol];
    //     // text width within the cell, excluding padding
    //     len_t tw = w - 2 * config->cell_pad_x; 
        
    //     for (len_t x = 0; x < table_width; x++) {
    //         // Process each column if needed
    //         flags = __PRINT_FLAG_NONE;
    //         char *cell_char = NULL;


    //         if (x >= xstart + w) {
    //             icol++;
    //             if (icol < self->col_count) {
    //                 w = col_width[icol];
    //                 tw = w - 2 * config->cell_pad_x;
    //                 xstart = x;

    //                 if (style->col_sep_char != NULL && icol > 0) {
    //                     // this should only happen on column boundaries after the first column
    //                     flags |= __PRINT_FLAG_COL_SEP;
    //                     // move the starting x position to account for the column separator
    //                     // so we are only measuring padding and text within the cell
    //                     xstart++;
    //                 }
    //             } else {
    //                 error(CODE_OVERFLOW, "cli_table_print: Column index: %d out of bounds", icol);
    //                 break;
    //             }
    //         }
            
    //         // cx is the column-relative x position within the current cell,
    //         // including padding but not borders or separators
    //         len_t cx = x - xstart;
    //         // tx is the text-relative x position within the cell, excluding padding
    //         int tx = cx - config->cell_pad_x; 

    //         // determine the print flags for the current cell based on its position and table style
    //         if (style->border_v != NULL && (x == 0 || x == table_width - 1)) {
    //             // current cell is part of the vertical border, either left or right edge of the table
    //             flags |= __PRINT_FLAG_BORDER;

    //             if (y > 0) {
    //                 // connects to another border cell above
    //                 flags |= __PRINT_FLAG_CONN_TOP;
    //             }
    //             if (y < table_height - 1) {
    //                 // connects to another border cell below
    //                 flags |= __PRINT_FLAG_CONN_BOTTOM;
    //             } 

    //             // row separator connections
    //             if (has_flag(flags, __PRINT_FLAG_ROW_SEP)) {
    //                 if (x == 0 && style->border_vr != NULL) {
    //                     // left vertical border that connects to a row on the right
    //                     flags |= __PRINT_FLAG_CONN_RIGHT;
    //                 } else if (x == table_width - 1 && style->border_vl != NULL) {
    //                     // right vertical border that connects to a row on the left
    //                     flags |= __PRINT_FLAG_CONN_LEFT;
    //                 }
    //             }
    //             // border corners
    //             if (style->border_h != NULL) {
    //                 if (x == 0 && y == 0 && style->border_tl != NULL) {
    //                     // top-left corner of the table
    //                     flags |= __PRINT_FLAG_CONN_RIGHT;
    //                 } else if (x == table_width - 1 && y == 0 && style->border_tr != NULL) {
    //                     // top-right corner of the table
    //                     flags |= __PRINT_FLAG_CONN_LEFT;
    //                 } else if (x == 0 && y == table_height - 1 && style->border_bl != NULL) {
    //                     // bottom-left corner of the table
    //                     flags |= __PRINT_FLAG_CONN_RIGHT;
    //                 } else if (x == table_width - 1 && y == table_height - 1 && style->border_br != NULL) {
    //                     // bottom-right corner of the table
    //                     flags |= __PRINT_FLAG_CONN_LEFT;
    //                 }
    //             }

    //             cell_char = __get_print_char(self, config, style, flags);
    //         } else if (style->border_h != NULL && (y == 0 || y == table_height - 1)) {
    //             // current cell is part of the horizontal border, either top or bottom edge of the table
    //             flags |= __PRINT_FLAG_BORDER;

    //             if (x > 0) {
    //                 // connects to another border cell to the left
    //                 flags |= __PRINT_FLAG_CONN_LEFT;
    //             }
    //             if (x < table_width - 1) {
    //                 // connects to another border cell to the right
    //                 flags |= __PRINT_FLAG_CONN_RIGHT;
    //             }
                
    //             // column separator connections
    //             if (has_flag(flags, __PRINT_FLAG_COL_SEP)) {
    //                 if (y == 0 && style->border_hb != NULL) {
    //                     // top horizontal border that connects to a column below
    //                     flags |= __PRINT_FLAG_CONN_BOTTOM;
    //                 } else if (y == table_height - 1 && style->border_ht != NULL) {
    //                     // bottom horizontal border that connects to a column above
    //                     flags |= __PRINT_FLAG_CONN_TOP;
    //                 }
    //             }
    //             // border corners
    //             if (style->border_v != NULL) {
    //                 if (x == 0 && y == 0 && style->border_tl != NULL) {
    //                     // top-left corner of the table
    //                     flags |= __PRINT_FLAG_CONN_BOTTOM;
    //                 } else if (x == table_width - 1 && y == 0 && style->border_tr != NULL) {
    //                     // top-right corner of the table
    //                     flags |= __PRINT_FLAG_CONN_BOTTOM;
    //                 } else if (x == 0 && y == table_height - 1 && style->border_bl != NULL) {
    //                     // bottom-left corner of the table
    //                     flags |= __PRINT_FLAG_CONN_TOP;
    //                 } else if (x == table_width - 1 && y == table_height - 1 && style->border_br != NULL) {
    //                     // bottom-right corner of the table
    //                     flags |= __PRINT_FLAG_CONN_TOP;
    //                 }
    //             }

    //             cell_char = __get_print_char(self, config, style, flags);
    //         } else if (has_flag(flags, __PRINT_FLAG_COL_SEP)) {
    //             // this is a column separator char
    //             flags |= __PRINT_FLAG_CONN_TOP;
    //             flags |= __PRINT_FLAG_CONN_BOTTOM;
    //             if (has_flag(flags, __PRINT_FLAG_ROW_SEP)) {
    //                 // this is a row_separator at the intersection of a column separator
    //                 flags |= __PRINT_FLAG_CONN_LEFT;
    //                 flags |= __PRINT_FLAG_CONN_RIGHT;
    //             }

    //             cell_char = __get_print_char(self, config, style, flags);
    //         } else if (has_flag(flags, __PRINT_FLAG_ROW_SEP)) {
    //             // this is a row separator char
    //             flags |= __PRINT_FLAG_CONN_LEFT;
    //             flags |= __PRINT_FLAG_CONN_RIGHT;
    //             if (has_flag(flags, __PRINT_FLAG_COL_SEP)) {
    //                 // this is a row_separator at the intersection of a column separator
    //                 flags |= __PRINT_FLAG_CONN_TOP;
    //                 flags |= __PRINT_FLAG_CONN_BOTTOM;
    //             }

    //             cell_char = __get_print_char(self, config, style, flags);
    //         } else { 
    //             if (cx < config->cell_pad_x || cx >= (w - config->cell_pad_x)) {
    //                 // this is within the horizontal padding area of the cell
    //                 if (flags != __PRINT_FLAG_NONE) {
    //                     warn("Cell padding area has unexpected flags set: %u", flags);
    //                 }
    //                 cell_char = style->padding_char;
    //             } else {
    //                 // this is within the content area of the cell
    //                 if (flags != __PRINT_FLAG_NONE) {
    //                     warn("Cell content area has unexpected flags set: %u", flags);
    //                 }
    //                 if (tx < 0) {
    //                     warn("Text-relative x position is negative: %d", tx);
    //                 } else if (cx >= (w - config->cell_pad_x)) {
    //                     warn("Text-relative x position exceeds cell content width: %d", tx);
    //                 } else if (tx >= tw) {
    //                     cell_char = style->empty_char;
    //                 } else {
    //                     cell_char = self->data + (irow * self->col_count * self->text_len) + (icol * self->text_len) + tx;
    //                 }
    //             }
    //         }

    //         if (cell_char == NULL) {
    //             warn("Cell character is null, using empty_char instead");
    //             cell_char = style->empty_char;
    //         }

    //         try_fail(cli_write(self->cli->writer, false, false, cell_char));

    //         // size_t cell_char_len = strlen((char*)&cell_char);

    //         // if (cell_char_len == 1) {
    //         //     cli_putc(self->cli, cell_char);
    //         // } else {
    //         //     cli_put(self->cli, &cell_char, cell_char_len);
    //         // }
    //     }

    //     try_fail(cli_newline(self->cli->writer, false));
    // }

    
    return CODE_SUCCESS;
}

code_t cli_table_dispose(cli_table_t *self) {
    validate_not_null(self);
    if (self->data != NULL) {
        mem->free(self->data);
        self->data = NULL;
    }
    self->cli = NULL;
    self->row_count = 0;
    self->col_count = 0;
    self->text_len = 0;
    return CODE_SUCCESS;
}



static const char *__skip_ansi(const char *s, int *out_len_skipped) {
    if (s == NULL) {
        if (out_len_skipped)
            *out_len_skipped = 0;
        return NULL;
    }

    int len = 0;
    if (*s == ANSI_ESCAPE_CHAR) {
        s++;
        len++;
        while (*s != 0) {
            len++;
            
            if (*s == ANSI_GRAPHICS_END_CHAR) {
                 // TODO: this assumes that ANSI escape sequences end with ANSI_GRAPHICS_END.
                // currently, this is the only way we detect the end of an ANSI escape sequence and
                // ansi_style seems to always end this way, but this parsing should be improved
                // to avoid incorrect parsing, endless parsing, etc.
                s++;
                break;
            }
            // if ((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z')) {
            //     break;
            // }
            s++;            
        }
    }
    
    if (out_len_skipped)
        *out_len_skipped = len;

    return s;
}

int cli_display_length(const char *s, int max_len, int *out_bytes) {
    if (s == NULL)
        return 0;

    bool in_ansi = false;
    int b = 0;
	int len;
	int display_len = 0;

	for (; *s != 0 && max_len > 0; s += len, max_len -= len) {
        if (*s == ANSI_ESCAPE_CHAR) {
            int skipped = 0;
            s = __skip_ansi(s, &skipped);
            len += skipped;
        } else {
            // if we are not in an ANSI escape sequence, process the character for display length.
            len = utf8_validate_cz(s);

            if (len == 0)
                break;
            else
                b += len;

            if (max_len > 0 && b >= max_len)
                break;
            
            display_len++;

            if (max_len < 0 && display_len >= -max_len)
                break;
        }
	}

	if (out_bytes)
		*out_bytes = b;
    
	return display_len;
}

int cli_extract(char *dst, const char *src, int start, int max_chars) {
	if (src == NULL || start < 0 || max_chars < 0)
		return CODE_INVALID_ARGS;

	int char_index = 0;
	int chars_extracted = 0;
	int bytes_extracted = 0;
	const char *s = src;
	char *d = dst;

	/* Skip characters until reaching the start index */
	while (*s != 0 && char_index < start) {
        if (*s == ANSI_ESCAPE_CHAR) {
            s = __skip_ansi(s, NULL);
        } else {
            int len = utf8_validate_cz(s);
            if (len == 0)
                return -1;
            s += len;
            char_index++;
        }
    }

	/* Extract up to max_chars characters */
	while (*s != 0 && (max_chars == 0 || (max_chars > 0 && chars_extracted < max_chars) || (max_chars < 0 && bytes_extracted < -max_chars))) {
        if (*s == ANSI_ESCAPE_CHAR) {
            s = __skip_ansi(s, NULL);
        } else {
            int len = utf8_validate_cz(s);
            if (len == 0)
                break;
            if (d)
                for (int i = 0; i < len; i++)
                    *d++ = s[i];
            s += len;
            chars_extracted++;
            bytes_extracted += len;
        }
	}

	if (d)
		*d = 0;

	return chars_extracted;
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
}

STARTUP_TASK(__cli_init, SET_PRIORITY(PRIORITY_MAX, -3), NULL);

#endif