#include "t3/cli.h"
#include "t3/containers/pool.h"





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

void ansi_log_init(ansi_log_t *self, stream_t *stream, bool auto_newline, bool auto_flush) {
    if (stream == NULL || stream == NULL || 
        !stream->can_seek(stream, STREAM_CHANNEL_WRITE) || 
        !stream->can_write(stream)) {
        error(CODE_INVALID_PARAM, "ansi_log_init: stream is null or not seekable or not writable");
        return;
    }
    self->stream = stream;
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

    // if (self->auto_flush) {
    //     hal_log_stream(self->log, self->log->config, self->severity, self->code, self->log->stream, valist_empty);
    // }
}

void ansi_log_style_end(ansi_log_t *self) {
    ansi_style_t *style = NULL;

    if (self->style_stack.count > 0) {
        style = stack_pop(&self->style_stack);
        // revert any modes that were set by the prev style
        ansi_style_revert_mode(style);
        // self->stream->write(self->stream, style->buf, strnlen(style->buf, sizeof(style->buf)));
        stream_write_strln(self->stream, style->buf, strlen(style->buf), sizeof(style->buf), false);

        ansi_style_reset(style);
        pool_return(&__ansi_style_pool, style);

        // if there is another style on the stack, use it
        style = stack_peek(&self->style_stack);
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
        stream_write_strv(self->stream, text, false, valist);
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
        stream_write_strv(self->stream, text, false, valist);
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

const char *__markdown_escape_chars = "\\`*_{}[]()<>/#+-.!|%";

void md_writer_init(md_writer_t *md, ansi_log_t *ansi, bool auto_newline, bool auto_flush) {
    md->ansi = ansi;
    md->auto_newline = auto_newline;
    md->auto_flush = auto_flush;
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

    
    npf_bufputc_ctx_t bufputc_ctx;
    npf_cnt_putc_ctx_t cntputc_ctx;

    npf_begin_stream(&bufputc_ctx, &cntputc_ctx, stream, max);

    while (p != NULL && *p != '\0' && n < max) {
        in = *p;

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

            // HEADLINE BLOCK (H1, H2, H3)
            } else if (in == '#') {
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
                    if (hlvl_open == 1) {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD, NULL, NULL);
                    } else if (hlvl_open == 2) {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_UNDERLINE, NULL, NULL);
                    } else {
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_UNDERLINE, NULL, NULL);
                    }
                }
                heading_start = NULL;
                content_start = NULL;
                hlvl_open = 0;
                hlvl_close = 0;
            } else if (hlvl_open > 0) {
                if (content_start == NULL) {
                    content_start = p;
                }

            // STRIKETHROUGH BLOCK (strike, underline, double underline)
            } else if (in == '~') {
                if (stlvl_open > 0) {
                    stlvl_close++;

                    if (stlvl_close == stlvl_open) {
                        len_t content_len = (p - stlvl_close) - (strike_start + stlvl_open);
                        if (content_len > 0) {
                            char content_buf[content_len];
                            memccpy(content_buf, strike_start, 0, content_len);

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
                        stlvl_open = 0;
                        stlvl_close = 0;
                    }
                } else {
                    stlvl_open++;
                    if (strike_start == NULL) {
                        strike_start = p;
                    }
                }

            // CODE BLOCK
            } else if (in == '`') {
                if (clvl_open > 0) {
                    clvl_close++;

                    if (clvl_close == clvl_open) {
                        len_t content_len = (p - clvl_close) - (code_start + clvl_open);
                        if (content_len > 0) {
                            char content_buf[content_len];
                            memccpy(content_buf, code_start, 0, content_len);

                            if (clvl_open == 1) {
                                ansi_log_style_print(ansi, content_buf, ANSI_STYLE_ITALIC, NULL, NULL);
                            } else if (clvl_open == 2) {
                                ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD, NULL, NULL);
                            } else {
                                ansi_log_style_print(ansi, content_buf, ANSI_STYLE_BOLD ANSI_SEP ANSI_STYLE_ITALIC, NULL, NULL);
                            }
                        }
                        code_start = NULL;
                        clvl_open = 0;
                        clvl_close = 0;
                    }
                } else {
                    clvl_open++;
                    if (code_start == NULL) {
                        code_start = p;
                    }
                }

            // LINK TEXT
            } else if (in == '[') {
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

                    len_t content_len = (link_text_end - 1) - (link_text_start + 1);
                    if (content_len > 0) {
                        char content_buf[content_len];
                        memccpy(content_buf, link_text_start, 0, content_len);
                        ansi_log_style_print(ansi, content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
                    }
                    link_text_start = NULL;
                    link_text_end = NULL;
                } else {
                    // TODO: error here? or just ignore? or print a literal?
                    out = in;
                }
            // LINK URL
            } else if (in == '(') {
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

                    len_t content_len = (link_url_end - 1) - (link_url_start + 1);
                    if (content_len > 0) {
                        char tag_content_buf[content_len];
                        memccpy(tag_content_buf, link_url_start, 0, content_len);
                        stream->write_byte(stream, "(");
                        ansi_log_style_print(ansi, tag_content_buf, ANSI_STYLE_UNDERLINE, NULL, NULL);
                        stream->write_byte(stream, ")");
                    }
                    link_url_start = NULL;
                    link_url_end = NULL;
                } else {
                    // TODO: error here? or just ignore? or print a literal?
                    out = in;
                }

            // HTML TAGS
            } else if (in == '/') {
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

            if (in == '\\') {
                if (escape_next) {
                    out = '\\';
                } else {
                    escape_next = true;
                }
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
                if (heading_start == NULL && style_start == NULL && strike_start == NULL && code_start == NULL && link_text_start == NULL && link_url_start == NULL) {
                    out = in;
                } else {
                    // don't print yet if were in a style block of some sort
                    // wait until the close tag and determine the style first
                }
            }
        }

        if (out != '\0') {
            try(stream->write_byte(stream, &out));
            out = '\0';
        }
        n++;
        p++;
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
    cli_writev(self, self->auto_terminate, self->auto_newline, format, valist);
    va_end(valist);
}

void cli_writer_init(cli_writer_t *cli, stream_t *stream, cli_writer_init_args_t *args) {
    cli->stream = stream;
    cli->auto_newline = args->auto_newline;
    cli->auto_terminate = args->auto_terminate;
    cli->write = __cli_write;

    ansi_log_init(&cli->ansi, stream, args->auto_newline, args->auto_flush);
    md_writer_init(&cli->md, &cli->ansi, args->auto_newline, args->auto_flush);
}

void cli_newline(cli_writer_t *cli) {
    stream_t *stream = cli->stream;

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

void cli_write(cli_writer_t *cli, bool terminate, bool newline, char *format, ...) {
    va_list valist;
    va_start(valist, format);
    cli_writev(cli, terminate, newline, format, valist);
    va_end(valist);
}

void cli_writev(cli_writer_t *cli, bool terminate, bool newline, char *format, va_list valist) {
    // stream_t *stream = config->stream == NULL ? log->stream : config->stream;
    stream_t *stream = cli->stream;

    stream_write_strv(stream, format, terminate && !newline, valist);

    if (newline) {
        cli_newline(cli);
    }
}

static void __cli_init() {
    pool_create_args_t pool_args = POOL_CREATE_ARGS_DEF();
    debug_name_set(&pool_args, "ansi_style_pool");
    pool_args.init_capacity = 4;
    pool_args.mem = mem;
    pool_args.item_type = (container_item_type_t){ .datatype = DATATYPE_OBJECT, .size_hint = sizeof(ansi_style_t) };
    pool_args.item_init.prealloc = true;
    pool_init(&__ansi_style_pool, &pool_args);
}

__initializer__(cli, __cli_init();)