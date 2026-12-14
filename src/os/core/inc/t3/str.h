#pragma once


#include "t3/core.h"
#include "t3/core/bin.h"
#include "t3/core/stream.h"
#include <stdarg.h>


#ifndef STR_NEWLINE
#define STR_NEWLINE "\n"
#endif

#ifndef STR_TERM
#define STR_TERM "\0"
#endif

#ifndef CHAR_TERM
#define CHAR_TERM '\0'
#endif

#ifndef CHAR_NEWLINE
#define CHAR_NEWLINE '\n'
#endif

#ifndef CHAR_EMPTY
#define CHAR_EMPTY '\0'
#endif

#ifndef CHAR_SPACE
#define CHAR_SPACE ' '
#endif

#ifndef CHAR_TAB
#define CHAR_TAB '\t'
#endif


typedef struct {
    stream_t *stream;
} str_builder_t;

typedef struct {
    char *init_text;
    len_t buf_len;
    ibuf_t *buf;
} str_stream_config_t;


bool is_space(char c);
bool is_digit(char c);
bool is_alpha(char c);
bool is_alnum(char c);
bool is_hex(char c);
bool is_octal(char c);
bool is_bin(char c);
bool is_lower(char c);
bool is_upper(char c);

void strclr(str_t *self);
code_t strset(str_t *str, char_t *text, str_len_t len);
code_t strla(str_t *self, char_t *text, str_len_t len);
str_t strl(char_t *text, str_len_t len, bool copy_text);
code_t stra(str_t *self, char_t *text);
str_t str(char_t *text, bool copy_text);
len_t strsize(char_t *str);
const char_t *strclone(const char_t *src);
const char_t *strlclone(const char_t *src, len_t len);
bool strempty(char_t *str);
void str_dispose(str_t *str);


code_t str_to_stream(str_t *str, stream_t *stream);
code_t str_stream_init(stream_t *self, str_stream_config_t *cfg);


void sb_init(str_builder_t *self, stream_t *stream);
void sb_append_char(str_builder_t *self, char c);
void sb_append(str_builder_t *self, char *text);
void sb_appendf(str_builder_t *self, char *format, ...);
void sb_appendv(str_builder_t *self, char *format, va_list valist);
void sb_append_line(str_builder_t *self, char *text);
void sb_append_linef(str_builder_t *self, char *format, ...);
void sb_append_linev(str_builder_t *self, char *format, va_list valist);
code_t sb_fill(str_builder_t *self, char c);
code_t sb_fill_from(str_builder_t *self, char c, len_t pos);
code_t sb_fill_chunk(str_builder_t *self, char c, len_t size);
code_t sb_fill_chunk_at(str_builder_t *self, char c, len_t pos, len_t size);
void sb_insert_char(str_builder_t *self, len_t index, char c);
void sb_insert(str_builder_t *self, len_t index, char *text);
void sb_insertf(str_builder_t *self, len_t index, char *format, ...);
void sb_remove_first(str_builder_t *self, char *pattern);
void sb_remove_last(str_builder_t *self, char *pattern);
void sb_remove_all(str_builder_t *self, char *pattern);
void sb_replace_first(str_builder_t *self, char *pattern, char *replacement);
void sb_replace_last(str_builder_t *self, char *pattern, char *replacement);
void sb_replace_all(str_builder_t *self, char *pattern, char *replacement);
void sb_remove(str_builder_t *self, len_t index, len_t len);
code_t sb_set_pos(str_builder_t *self, len_t index);
index_t sb_get_pos(str_builder_t *self);
len_t sb_get_len(str_builder_t *self);
code_t sb_clear(str_builder_t *self);
code_t sb_to_str(str_builder_t *self, char **pstr);
void sb_finish(str_builder_t *self);
void sb_dispose(str_builder_t *self);

