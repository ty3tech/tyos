#include "t3/cli.h"
#include "t3/str.h"
#include "t3/core/events.h"
#include "t3/core/stream.h"
#include "t3/containers/pool.h"


#define __CLI_MIN_WIDTH 32

const va_list valist_empty = {0};

static const char __heading_exclam[] = "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!";
static const char __heading_up[] = "^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^";
static const char __heading_eq[] = "=========================================================";
static const char __heading_dash[] = "---------------------------------------------------------";

cli_heading_t cli_heading1 = {
    .open = __heading_exclam,
    .close = __heading_up,
    .walls = "!!!",
    .newline_before = true,
    .newline_after = true
};

cli_heading_t cli_heading2 = {
    .open = __heading_eq,
    .close = __heading_eq,
    .walls = "||",
    .newline_before = true,
    .newline_after = true
};

cli_heading_t cli_heading3 = {
    .open = __heading_dash,
    .close = __heading_dash,
    .walls = "|",
    .newline_before = true,
    .newline_after = true
};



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
    // char *p = memccpy(style->buf, ANSI_GRAPHICS_BEGIN ANSI_RESET ANSI_GRAPHICS_END, 0, sizeof(style->buf) - 1);
    char *p = style->buf;
    if (style->mode != NULL || style->fg_color != NULL || style->bg_color != NULL) {
        p = memccpy(p, ANSI_GRAPHICS_BEGIN, 0, end - p);
    
        if (style->mode != NULL) {
            p = memccpy(p - 1, style->mode, 0, end - p);
            p = memccpy(p - 1, ANSI_SEP, 0, end - p);
        }
        if (style->fg_color != NULL) {
            p = memccpy(p - 1, style->fg_color, 0, end - p);
            p = memccpy(p - 1, ANSI_SEP, 0, end - p);
        }
        if (style->bg_color != NULL) {
            p = memccpy(p - 1, style->bg_color, 0, end - p);
            p = memccpy(p - 1, ANSI_SEP, 0, end - p);
        }
        // p - 2 to remove the last separator
        p = memccpy(p - 2, ANSI_GRAPHICS_END, 0, end - p);
    } else {
        // shouldn't ever reach here, at least one of the fields must be set
        // defaults should ensure that all fields are actually set
        p[0] = '\0';
    }
}

// TODO: these revert functions share a lot of code (mode revert), find a way 
// to extract that to a common function, or make one callable by the other
// without extra overhead
char *ansi_style_revert(ansi_style_t *style, ansi_style_t *revert_to) {
    char revert_buf[16];

    if (style->mode != NULL) {
        uint8_t mode_len = strnlen(style->mode, sizeof(style->buf));

        if (mode_len < 1 || style->mode[0] == '\0') {
            return NULL;
        }
        
        char *end = revert_buf + sizeof(revert_buf);
        memccpy(revert_buf, ANSI_GRAPHICS_BEGIN, 0, sizeof(revert_buf) - 1);
        uint8_t p = sizeof(ANSI_GRAPHICS_BEGIN) - 1;

        // TODO: can we get rid of buffer and write directly to stream?
        for (int i = p; i < mode_len; i++) {
            if (style->mode[i] == '\0') {
                break;
            }
            if (style->mode[i] == ';') {
                // echo separators
                revert_buf[p++] = ';';
                // p = memccpy(p - 1, ';', 0, end - p);
            } else if (style->mode[i] == '0') {
                // no special revert needed for reset
                revert_buf[p++] = '0';
                // p = memccpy(p - 1, '\0', 0, end - p);
            } else {
                revert_buf[p++] = '2';
                // p = memccpy(p - 1, '2', 0, end - p);

                if (style->mode[i] == '1') {
                    // bold is reset with 22m
                    revert_buf[p++] = '2';
                    // p = memccpy(p - 1, '2', 0, end - p);
                } else {
                    // everything else is reset with 2?m where ? is the mode char
                    // i.e. italic (3m) is reset with 23m, etc.
                    revert_buf[p++] = style->mode[i];
                    // p = memccpy(p - 1, style->mode[i], 0, end - p);
                }
            }
        }
        revert_buf[p++] = (ANSI_GRAPHICS_END)[0];
        revert_buf[p] = '\0';
        // p = memccpy(p - 1, ANSI_GRAPHICS_END, 0, end - p);
        memccpy(style->buf, revert_buf, 0, sizeof(style->buf));
        style->mode = revert_buf;
    } else if (revert_to != NULL) {
        memccpy(revert_buf, revert_to->mode, 0, sizeof(revert_buf));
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
    memccpy(revert_buf, ANSI_GRAPHICS_BEGIN, 0, sizeof(revert_buf) - 1);
    uint8_t p = sizeof(ANSI_GRAPHICS_BEGIN) - 1;

    // TODO: can we get rid of buffer and write directly to stream?
    for (int i = p; i < mode_len; i++) {
        if (style->mode[i] == '\0') {
            break;
        }
        if (style->mode[i] == ';') {
            // echo separators
            revert_buf[p++] = ';';
            // p = memccpy(p - 1, ';', 0, end - p);
        } else if (style->mode[i] == '0') {
            // no special revert needed for reset
            revert_buf[p++] = '0';
            // p = memccpy(p - 1, '\0', 0, end - p);
        } else {
            revert_buf[p++] = '2';
            // p = memccpy(p - 1, '2', 0, end - p);

            if (style->mode[i] == '1') {
                // bold is reset with 22m
                revert_buf[p++] = '2';
                // p = memccpy(p - 1, '2', 0, end - p);
            } else {
                // everything else is reset with 2?m where ? is the mode char
                // i.e. italic (3m) is reset with 23m, etc.
                revert_buf[p++] = style->mode[i];
                // p = memccpy(p - 1, style->mode[i], 0, end - p);
            }
        }
    }
    revert_buf[p++] = (ANSI_GRAPHICS_END)[0];
    revert_buf[p] = '\0';
    // p = memccpy(p - 1, ANSI_GRAPHICS_END, 0, end - p);
    memccpy(style->buf, revert_buf, 0, sizeof(style->buf));
    style->mode = style->buf;
    return style->buf;
}

void ansi_style_dispose(ansi_style_t *style) {
    ansi_style_reset(style);
    pool_return(&__ansi_style_pool, style);
}

void ansi_log_init(ansi_log_t *self, cli_writer_t *cli, bool auto_newline, bool auto_flush) {
    if (cli == NULL || cli->stream == NULL || 
        !cli->stream->can_seek(cli->stream, STREAM_CHANNEL_WRITE) || 
        !cli->stream->can_write(cli->stream)) {
        error(CODE_INVALID_PARAM, "ansi_log_init: cli is null or stream is not seekable or not writable");
        return;
    }
    self->cli = cli;
    self->stream = cli->stream;
    self->auto_flush = auto_flush;
    self->auto_newline = auto_newline;
    stack_create_args_t args = STACK_CREATE_ARGS_DEF();
    debug_name_set(&args, "style_stack");
    args.init_capacity = 4;
    stack_init(&self->style_stack, &args);
    ansi_log_reset(self);
}

void ansi_log_reset(ansi_log_t *self) {
    self->stream->seek(self->stream, STREAM_CHANNEL_ANY, 0, NULL);
    ansi_style_set(&self->def_style, NULL, NULL, NULL);
}

void ansi_log_style_begin(ansi_log_t *self, const char *mode, const char *fg_color, const char *bg_color) {
    ansi_style_t *style = pool_take(&__ansi_style_pool);
    ansi_style_set(style, mode, fg_color, bg_color);
    stack_push(&self->style_stack, style);
    
    stream_write_strln(self->stream, style->buf, strlen(style->buf), sizeof(style->buf), false);
}

void ansi_log_style_end(ansi_log_t *self) {
    ansi_style_t *style = NULL;

    if (self->style_stack.count > 0) {
        style = stack_pop(&self->style_stack);

        if (style != NULL) {
            // revert any modes that were set by the prev style
            ansi_style_revert_mode(style);
            // self->stream->write(self->stream, style->buf, strnlen(style->buf, sizeof(style->buf)));
            stream_write_strln(self->stream, style->buf, strlen(style->buf), sizeof(style->buf), false);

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
    stream_write_strln(self->stream, style->buf, strlen(style->buf), sizeof(style->buf), false);

    if (self->auto_flush) {
        ansi_log_flush(self, self->auto_newline);
    }
}

void ansi_log_style_print(ansi_log_t *self, char *text, const char *mode, const char *fg_color, const char *bg_color, ...) {
    va_list valist;
    va_start(valist, bg_color);
    ansi_log_style_printv(self, text, mode, fg_color, bg_color, valist);
    va_end(valist);
}

void ansi_log_style_printv(ansi_log_t *self, char *text, const char *mode, const char *fg_color, const char *bg_color, va_list valist) {
    ansi_style_t style;
    //create a temp style to write the text
    ansi_style_set(&style, mode, fg_color, bg_color);
    stream_write_strn(self->stream, style.buf, sizeof(style.buf), false);
    // write the text itself
    if (valist_is_empty(valist)) {
        stream_write_str(self->stream, text, false);
    } else {
        stream_write_strv(self->stream, false, text, valist);
    }
    // revert the temp style
    ansi_style_revert_mode(&style);
    stream_write_strn(self->stream, style.buf, sizeof(style.buf), false);

    // return to the previous style
    ansi_style_t *rev_style = stack_peek(&self->style_stack);
    if (rev_style == NULL) {
        rev_style = &self->def_style;
    }

    stream_write_strn(self->stream, rev_style->buf, sizeof(rev_style->buf), false);

    if (self->auto_flush) {
        ansi_log_flush(self, self->auto_newline);
    }       
}

void ansi_log_print(ansi_log_t *self, char *text) {
    ansi_log_printv(self, text, valist_empty);
}

void ansi_log_printf(ansi_log_t *self, char *text, ...) {
    va_list valist;
    va_start(valist, text);
    ansi_log_printv(self, text, valist);
    va_end(valist);
}

void ansi_log_printv(ansi_log_t *self, char *text, va_list valist) {
    if (valist_is_empty(valist)) {
        stream_write_str(self->stream, text, false);
    } else {
        stream_write_strv(self->stream, false, text, valist);
    }
}

code_t ansi_log_flush(ansi_log_t *self, bool add_newline) {
    if (self->stream->can_flush(self->stream)) {
        if (add_newline) {
            stream_write_str(self->stream, "\n", true);
        } else {
            stream_write_str(self->stream, "", true);
        }
        
        return self->stream->flush(self->stream);
    }

    return CODE_UNHANDLED;
}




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
                    memccpy(content_buf, content_start, 0, content_len);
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
                    memccpy(content_buf, content_start, 0, content_len);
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
                    memccpy(content_buf, content_start, 0, content_len);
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
                    memccpy(content_buf, content_start, 0, content_len);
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
                                    cli_putc(ansi, ' ');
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
                            cli_putc(ansi, ' ');

                            if (bp == content_buf) {
                                // don't forget the first character
                                cli_putc(ansi, *bp);
                                cur_width++;
                            }
                        } else {
                            cli_putc(ansi, *bp);
                            cur_width++;
                        }
                        bp++;
                    }
                    
                    // cli_putc(ansi, ' ');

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
                    memccpy(content_buf, content_start, 0, content_len);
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
                    memccpy(content_buf, content_start, 0, content_len);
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
                    memccpy(open_tag, open_tag_start, 0, open_tag_start - open_tag_end);
                    char close_tag[(close_tag_start + tag_terminated + 1) - (close_tag_end - 1)];
                    memccpy(close_tag, close_tag_start, 0, close_tag_start - close_tag_end);
                    uint8_t tag_len = strnlen(open_tag, sizeof(open_tag));

                    if (strncmp(open_tag, close_tag, sizeof(open_tag)) == 0) {
                        // open/close tags agree, process tag contents
                        len_t tag_content_len = close_tag_start - open_tag_end;
                        if (tag_content_len > 0) {
                            char tag_content_buf[tag_content_len];
                            memccpy(tag_content_buf, open_tag_end, 0, tag_content_len);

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





/********* CLI_WRITER *********/
static void __cli_write(cli_writer_t *self, char *format, ...) {
    va_list valist;
    va_start(valist, format);
    cli_writev(self, self->auto_newline, self->auto_terminate, format, valist);
    va_end(valist);
}

void cli_writer_init(cli_writer_t *cli, stream_t *stream, cli_writer_init_args_t *args) {
    cli->stream = stream;
    cli->width = args->width < __CLI_MIN_WIDTH ? __CLI_MIN_WIDTH : args->width;
    cli->auto_newline = args->auto_newline;
    cli->auto_terminate = args->auto_terminate;
    cli->write = __cli_write;

    ansi_log_init(&cli->ansi, cli, args->auto_newline, args->auto_flush);
    md_writer_init(&cli->md, &cli->ansi, args->auto_newline, args->auto_flush);
}

void cli_newline(cli_writer_t *cli, bool terminate) {
    stream_t *stream = cli->stream;

    if (stream_write_str(stream, "\n", terminate) == CODE_STREAM_NOT_WRITABLE) {
        if (stream->can_seek(stream, STREAM_CHANNEL_WRITE)) {
            // if it's a seekable stream, we can just seek back 2 bytes to overwrite the last char
            stream->seek(stream, STREAM_CHANNEL_WRITE, stream->get_pos(stream, STREAM_CHANNEL_WRITE) - 2, NULL);
            stream_write_str(stream, "\n", terminate);
        } else {
            // going to end up truncating the message and missing a newline...
            // warn(CODE_STREAM_NOT_SEEKABLE, "log_write: failed to seek to beginning of stream");
        }
    }
}

void cli_heading(cli_writer_t *cli, cli_heading_t *heading, bool terminate, char *format, va_list valist) {
    if (format == NULL) {
        return;
    }
    
    // if both open and close exist, calculate the length of the heading from the avg of them
    // otherwise take whichever is not NULL
    // if open and close are both NULL, just print the format string
    len_t heading_len = (heading->open != NULL && heading->close != NULL) ? 
        ((strnlen(heading->open, cli->width) + strnlen(heading->close, cli->width)) / 2) : 
        (heading->open != NULL ? strnlen(heading->open, cli->width) : 
        (heading->close != NULL ? strnlen(heading->close, cli->width) : 0));

    if (heading->newline_before) {
        cli_newline(cli, false);
    }

    if (heading->open != NULL) {
        cli_write(cli, true, false, (char*)heading->open);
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
                cli_write(cli, false, false, (char*)heading->walls);
            }

            if (pad_len > cli->width) {
                // something went wrong...
                pad_len = 0;
            }

            if (pad_len > 0) {
                char pad[pad_len + 1];
                memset(pad, ' ', pad_len);
                pad[pad_len] = '\0';

                cli_write(cli, false, false, pad);
                cli_writev(cli, heading->walls == NULL, false, format, valist);

                if (heading->walls != NULL) {
                    cli_write(cli, false, false, pad);
                    cli_write(cli, true, false, (char*)heading->walls);
                }
            } else {
                // if we reach here something went wrong, just print the msg
                cli_writev(cli, true, false, format, valist);
            }
        }
    } else {
        cli_writev(cli, true, false, format, valist);
    }

    if (heading->close != NULL) {
        cli_write(cli, true, !heading->newline_after, (char*)heading->close);
    }

    if (heading->newline_after) {
        cli_newline(cli, true);
    }
}

void cli_putc(ansi_log_t *self, char c) {
    self->stream->write_byte(self->stream, &c);
}

void cli_put(ansi_log_t *self, void *c, len_t len) {
    self->stream->write(self->stream, c, len);
}

void cli_write(cli_writer_t *cli, bool newline, bool terminate, char *format, ...) {
    va_list valist;
    va_start(valist, format);
    cli_writev(cli, newline, terminate, format, valist);
    va_end(valist);
}

void cli_writev(cli_writer_t *cli, bool newline, bool terminate, char *format, va_list valist) {
    stream_t *stream = cli->stream;

    stream_write_strv(stream, terminate && !newline, format, valist);

    if (newline) {
        cli_newline(cli, terminate);
    }
}






/********* CLI_READER *********/

// static len_t __cli_reader_read_available__(cli_reader_t *self, void **pbuf, len_t pbuf_len) {
//     stream_t *stream = self->stream;
//     len_t avail = 0;
//     len_t read = 0;
//     void *tmp = NULL;
//     void *buf = NULL;

//     if (stream->can_seek(stream, STREAM_CHANNEL_READ)) {
//         avail = stream->get_len(stream, STREAM_CHANNEL_READ);
//     }

//     if (avail > 0 && avail <= (pbuf_len > 0 ? pbuf_len : CLI_READER_BUF_SIZE)) {
//         // if we can read the entire buffer in one go, just use our local buffer
//         if (pbuf == NULL && *pbuf == NULL) {
//             void *pbuf_tmp;
//             pbuf = &pbuf_tmp;
//             *pbuf = self->buffer;
//             buf = *pbuf;
//             pbuf_len = CLI_READER_BUF_SIZE;
//         } else {
//             buf = *pbuf;
//         }
        
//         len_t read = stream->read(stream, buf, avail);
//         debug("read %d bytes from uart", read);
//     } else {
//         // either we don't know the length, or it's more than our personal buffer so
//         // we have to fabricate the buffer here

//         // if avail > 0 it indicates that we have the size, it's just bigger than
//         // our local buffer so use that size, otherwise use the default buffer size
//         len_t tmp_size = pbuf_len > 0 ? pbuf_len : (avail > 0 ? avail : CLI_READER_BUF_SIZE);
//         if (pbuf == NULL || *pbuf == NULL) {
//             tmp = mem->alloc0(tmp_size);
//             if (tmp == NULL) {
//                 return error(CODE_ALLOC_FAIL, "cli_reader: failed to allocate buffer");
//             }
//             void *pbuf_tmp;
//             pbuf = &pbuf_tmp;
//             *pbuf = tmp;
//             buf = *pbuf;
//         } else {
//             buf = *pbuf;
//         }

//         while (stream->can_read(stream)) {
//             read += stream->read(stream, buf + read, tmp_size);

//             if (read == tmp_size) {
//                 // we've filled the buffer, so we need to read more
//                 tmp_size += CLI_READER_BUF_SIZE;
//                 void *tmp2 = mem->realloc(tmp, tmp_size);

//                 if (tmp2 == NULL) {
//                     mem->free(tmp);
//                     return error(CODE_ALLOC_FAIL, "cli_reader: failed to reallocate buffer");
//                 }

//                 tmp = tmp2;
//                 *pbuf = tmp;
//                 buf = *pbuf;
//             } else {
//                 // should indicate we've reached EOS
//                 break;
//             }
//         }

//         if (avail == 0) {
//             avail = read;
//         }
//         if (pbuf_len == 0) {
//             pbuf_len = tmp_size;
//         }
//     }

//     if (read > 0 && buf != NULL) {
//         char *str = (char *)buf;
//         if (self->auto_newline && str[read - 1] != '\n') {
            
//             warn("uart rx did not end with newline, adding one");
//             str[read++] = '\n';
//         }
//         // TODO: do we include the null terminator here in the length/read if this?
//         if (self->auto_terminate && str[read] != 0) {
//             if (read == pbuf_len) {
//                 // we have to move back and overwrite the last character. without null
//                 // termination this could lead to buffer overflows and such
//                 read--;
//             }
//             str[read] = 0;
//             warn("uart rx was not null terminated");
//         }
        
//         event_emit(&self->on_receive, self, str);

//         if (self->auto_parse_cmds && self->on_cmd.subscriber_count > 0) {
//             cli_cmd_t cmd;
//             if_try (cli_reader_parse_cmd(self, str, &cmd)) {
//                 event_emit(&self->on_cmd, self, &cmd);
//             }
//         }
//     } else {
//         warn("cli_reader: __cli_reader_stream_rx event triggered but stream is empty");
//     }

//     if (tmp != NULL) {
//         mem->free(tmp);
//     }

//     return read;
// }


static len_t __cli_reader_read_available(cli_reader_t *self, void **pbuf, len_t pbuf_len) {
    len_t avail = 0;
    len_t read = 0;
    void *tmp = NULL;
    void *buf = NULL;
    char c;
    code_t result = CODE_SUCCESS;
    bool found_newline = false;
    len_t start_len = self->writer.len;

    while (self->stream->can_read(self->stream)) {
        result = self->stream->read_byte(self->stream, &c);

        if (result == CODE_SUCCESS) {
            if (c == '\n') {
                found_newline = true;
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

    event_emit(&self->on_receive, self, self->writer.data->buf + start_len);

    if (found_newline) {
        if (self->auto_parse_cmds && self->on_cmd.subscriber_count > 0) {
            cli_cmd_t cmd;
            if_try (cli_reader_parse_cmd(self, self->writer.data->buf, &cmd)) {
                event_emit(&self->on_cmd, self, &cmd);
            }
        }
        bin_writer_reset(&self->writer, 0);
    }

    return read;
}

static void __cli_reader_stream_rx_handler(event_t *event, void *sender, void *args, void *state) {
    cli_reader_t *self = (cli_reader_t*)state;
    __cli_reader_read_available(self, NULL, 0);
}

code_t cli_reader_init(cli_reader_t *self, stream_t *input_stream) {
    validate(self != NULL);
    validate(input_stream != NULL);
    validate(input_stream->can_read != NULL && has_flags(input_stream->cfg.caps, STREAM_CAPS_READ));

    self->auto_newline = false;
    self->auto_terminate = true;
    self->auto_parse_cmds = true;
    
    self->stream = input_stream;
    event_init(&self->on_receive);

    blob_init(&self->buf, NULL, CLI_READER_BUF_SIZE, false);
    bin_writer_init(&self->writer, self->buf.ibuf, 0, DATABOUNDS_EXPAND);
    bin_reader_init(&self->reader, self->buf.ibuf, 0, DATABOUNDS_EXPAND);

    event_manager_subscribe(&input_stream->events, &STREAM_EVENT_RX, __cli_reader_stream_rx_handler, self);
}

code_t cli_reader_parse_cmd(cli_reader_t *self, char *cmd, cli_cmd_t *out_cmd) {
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
    out_cmd->name = NULL;
    out_cmd->args = NULL;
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
        out_cmd->name = (char *)mem->alloc(cmd_len + 1);
        strncpy(out_cmd->name, cmd_start, cmd_len);
        out_cmd->name[cmd_len] = '\0';
    }

    // Parse the arguments
    p = cmd_end;
    while (*p != '\0') {
        if (arg_start == NULL && !is_space(*p)) {
            if (*p == '"') {
                in_quotes = true;
                arg_start = p + 1;
            } else {
                arg_start = p;
            }
        } else if (arg_start != NULL && ((in_quotes && *p == '"') || (!in_quotes && is_space(*p)) || *(p + 1) == '\0')) {
            arg_end = (in_quotes && *p == '"') ? p : (is_space(*p) ? p : p + 1);
            len_t arg_len = arg_end - arg_start;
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

    return CODE_SUCCESS;
}

len_t cli_reader_read_available(cli_reader_t *self, void *buf, len_t max_len, bool wait_for_data) {
    stream_t *stream = self->stream;
    validate(stream->can_read != NULL && stream->can_read(stream));
    len_t read = 0;

    while (!read < max_len) {
        if (stream->can_read(stream)) {
            read = __cli_reader_read_available(self, &buf, max_len);
        }

        // wait for data to be available
        if (wait_for_data) {
            sleep_us(100);
        } else {
            break;
        }
    }

    return read;
}

void cli_cmd_dispose(cli_cmd_t *cmd) {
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
}




static void __cli_init() {
    pool_create_args_t pool_args = POOL_CREATE_ARGS_DEF();
    debug_name_set(&pool_args, "ansi_style_pool");
    pool_args.init_capacity = 4;
    pool_args.mem = mem;
    pool_args.item_type = (container_item_type_t){ .datatype = DATATYPE_OBJECT, .size_hint = sizeof(ansi_style_t) };
    pool_args.item_init.prealloc = true;
    log_config_t log_config = LOG_CONFIG_CREATE_ARGS_DEF();
    log_config.threshold = LOG_NONE;
    pool_args.log_config = &log_config;
    pool_init(&__ansi_style_pool, &pool_args);
}

__initializer__(cli, 
    __cli_init();
)
