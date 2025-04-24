#include "t3/str.h"
#include "t3/core.h"
#include "t3/core/mem.h"
#include "t3/core/stream.h"




bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

bool is_alpha(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

bool is_alnum(char c) {
    return is_alpha(c) || is_digit(c);
}

bool is_hex(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
}

bool is_octal(char c) {
    return c >= '0' && c <= '7';
}

bool is_bin(char c) {
    return c == '0' || c == '1';
}

bool is_lower(char c) {
    return c >= 'a' && c <= 'z';
}

bool is_upper(char c) {
    return c >= 'A' && c <= 'Z';
}


void strclr(str_t *str) {
    if (str == NULL) {
        return;
    }

    if (str->was_allocated) {
        str_dispose(str);
    }

    str->text = NULL;
    str->len = 0;
    str->null_term = false;
}

// TODO: bool allow_truncate?
code_t strset(str_t *str, char_t *text, str_len_t len) {
    code_t result = CODE_SUCCESS;
    if (str == NULL) {
        return error(CODE_NULL_REF, "string is null");
    }

    str_len_t act_len = strnlen(text, len);

    if (act_len > str->len) {
        return error(CODE_OVERFLOW, "string length %i exceeds allocated length %i", act_len, str->len);
    }
    
    char *end = mem->ccpy(str->text, text, '\0', act_len);

    if (end - text != act_len) {
        error(CODE_PARSE_FAIL, "string actual len %i does not match expected len %i", end - text, act_len);
    }
    
    if (str->text[act_len] != '\0') {
        str->text[act_len] = '\0';
        warn("string was not null terminated: %s", text);
    }

    str->text = text;
    str->len = end - text;
    str->null_term = true;

    return result;
}

// string length already-allocated
code_t strla(str_t *self, char_t *text, str_len_t len) {
    if (self->was_allocated) {
        str_dispose(self);
    }
    
    if (strempty(text)) {
        if (len > 0) {
            // create empty but allocated string of length len
            self->text = mem->alloc(sizeof(char) * (len + 1));
            memset((void *)self->text, 0, len + 1);
            self->len = len;
            self->null_term = true;
            self->was_allocated = true;
            return CODE_SUCCESS;
        } else {
            // create empty string
            self->text = NULL;
            self->len = len;
            self->null_term = false;
            self->was_allocated = false;
            return CODE_SUCCESS;
        }
    }

    char_t *null_term = memchr(text, '\0', TEXT_LEN);

    self->text = text;
    self->null_term = (null_term != NULL);
    self->len = len;
    self->was_allocated = false;

    if (null_term != NULL) {
        if ((null_term - text) != len) {
            // string is not null terminated, or is a substring. copy into new buffer
            char_t *buf = mem->alloc(len + 1);
            strncpy(buf, text, len);
            buf[len] = '\0';
            self->text = buf;
            self->was_allocated = true;
            // warn("string length %i does not match null terminator pos %i", len, null_term - text);
        }
    }

    return CODE_SUCCESS;
}

str_t strl(char_t *text, str_len_t len, bool copy_text) {
    str_t result = STR_EMPTY;
    if (text != NULL) {
        char_t *null_term = NULL;
        null_term = memchr(text, '\0', len);
        str_len_t actual_len = (null_term == NULL) ? len : null_term - text;

        if (copy_text) {
            result.text = mem->alloc(actual_len + 1);
            null_term = memcpy(result.text, text, actual_len);
            result.was_allocated = true;
        } else {
            result.text = text;
            result.was_allocated = false;
        }

        if (null_term == NULL) {
            // string was not null terminated, or longer than len. terminate what we have
            result.text[actual_len] = '\0';
        }
        result.null_term = true;
        result.len = actual_len;
    }
    return result;
}

code_t stra(str_t *self, char_t *text) {
    if (self->was_allocated) {
        str_dispose(self);
    }

    if (strempty(text)) {
        self->text = NULL;
        self->len = 0;
        self->null_term = false;
        self->was_allocated = false;
        return CODE_SUCCESS;
    }

    char_t *null_term = memchr(text, '\0', TEXT_LEN);

    if (null_term == NULL) {
        return error(CODE_PARSE_FAIL, "string not null terminated: %s", str);
    }

    self->text = text;
    self->null_term = true;
    self->len = null_term - text;
    self->was_allocated = false;

    return CODE_SUCCESS;
}

str_t str(char_t *text, bool copy_text) {
    if (text == NULL) {
        return (str_t){0};
    }

    str_t result = {0};
    char_t *null_term = memchr(text, '\0', TEXT_LEN);

    if (copy_text) {
        if (null_term == NULL) {
            result.text = mem->alloc(TEXT_LEN);
            strlcpy(result.text, text, TEXT_LEN - 1);
            result.text[TEXT_LEN - 1] = '\0';
            result.len = TEXT_LEN - 1;
        } else {
            result.text = mem->alloc(null_term - text + 1);
            strncpy(result.text, text, null_term - text);
            result.text[null_term - text] = '\0';
            result.len = null_term - text;
        }

        result.null_term = true;
        result.was_allocated = true;
    } else {
        result.text = text;
        if (null_term == NULL) {
            result.null_term = false;
            result.len = TEXT_LEN;
        } else {
            result.null_term = true;
            result.len = null_term - text;
        }
        result.was_allocated = false;
    }

    return result;

    // code_t code = stra(&result, text);
    // if (code != CODE_SUCCESS) {
    //     return (str_t){0};
    // } else {
    //     return result;
    // }

    // char *null_term = memchr(text, '\0', TEXT_LEN);

    // if (null_term == NULL) {
    //     // text_t str;
    //     // mem->ccpy(str, text, '\0', TEXT_LEN);
    //     error(CODE_PARSE_FAIL, "string not null terminated: %s", str);
    //     return (str_t){0};
    // }

    // return (str_t){
    //     .text = text,
    //     .null_term = true,
    //     .len = null_term - text,
    // };
}

bool strempty(char_t *str) {
    return str == NULL || strnlen(str, 1) == 0 || str[0] == '\0';
}

len_t strsize(char_t *str) {
    if (str == NULL) {
        // null string is serialized as a single \0 byte
        return sizeof(char_t);
    }

    // strings are serialized with a size byte before them to ensure null termination is not necessary
    len_t len = strnlen(str, 0xfe) + 1;

    return sizeof(char_t) * len;
}

const char_t *strclone(const char_t *src) {
    if (src == NULL) {
        return NULL;
    }

    len_t len = strnlen(src, 0xfe) + 1;

    char_t *dest = mem->alloc(len);
    strncpy(dest, src, len - 1);
    dest[len - 1] = '\0';
    return dest;   
}

const char_t *strlclone(const char_t *src, len_t len) {
    if (src == NULL) {
        return NULL;
    }

    if (src[len] == '\0') {
        return strclone(src);
    }

    char_t *dest = mem->alloc(len + 1);
    strncpy(dest, src, len);
    dest[len] = '\0';
    return dest;   
}

void str_dispose(str_t *str) {
    if (str == NULL) {
        return;
    }
    
    if (str->was_allocated) {
        mem->free((void *)str->text);
        str->was_allocated = false;
    }

    strclr(str);
}








/******** STR_STREAM *********/
#define STR_BUILDER_TEXT_SANITY_LEN 512
// TODO: explicit function to add large, unconstrained chunks of text that aren't 
// length verified against STR_BUILDER_TEXT_SANITY_LEN
//

code_t str_to_stream(str_t *str, stream_t *stream) {
    str_stream_config_t cfg = {
        .buf = NULL,
        .buf_len = 0,
        .init_text = str->text
    };
    return str_stream_init(stream, &cfg);
}

code_t str_stream_init(stream_t *stream, str_stream_config_t *cfg) {
    bool has_init = false;
    bool text_written = false;

    if (cfg != NULL) {
        if (cfg->buf != NULL) {
            bin_stream_init(stream, cfg->buf, NULL, DATABOUNDS_EXPAND);
            has_init = true;
        } else if (!strempty(cfg->init_text)) {
            blob_t *buf = blob_alloc(strnlen(cfg->init_text, STR_BUILDER_TEXT_SANITY_LEN));
            bin_stream_init(stream, buf->ibuf, NULL, DATABOUNDS_EXPAND);
            has_init = true;
            text_written = true;
        } else if (cfg->buf_len > 0) {
            blob_t *buf = blob_alloc(cfg->buf_len);
            bin_stream_init(stream, buf->ibuf, NULL, DATABOUNDS_EXPAND);
            has_init = true;
        }
    }

    if (!has_init) {
        bin_stream_init_blob(stream, NULL, NULL, DATABOUNDS_EXPAND);
    }

    if (!text_written && !strempty(cfg->init_text)) {
        stream_write_strn(stream, cfg->init_text, STR_BUILDER_TEXT_SANITY_LEN, true);
        return CODE_SUCCESS;
    }
    
    return CODE_NO_DATA;
}






/******** STR_BUILDER *********/
void sb_init(str_builder_t *self, stream_t *stream) {
    if (stream->input != stream->output) {
        // if the stream has separate input and output buffers, warn that we may not be able to read what we write
        warn("sb_init: stream does not have the same input and output buffers. read/write may not work as expected and seek ops will use STREAM_CHANNEL_ANY.");
    }
    if (!stream->can_read(stream)) {
        warn("sb_init: stream is not readable, str_builder will be write-only");
    }
    if (!stream->can_write(stream)) {
        warn("sb_init: stream is not writable, str_builder will be read-only");
    }
    if (!stream->can_seek(stream, STREAM_CHANNEL_WRITE)) {
        warn("sb_init: stream is not seekable, str_builder will be forward-only, and can only be written to once");
    }
    if (!stream->can_seek(stream, STREAM_CHANNEL_READ)) {
        warn("sb_init: stream is not seekable, str_builder will be forward-only, and can only be read from once");
    }

    self->stream = stream;
}

// TODO: should these all return code_t? or should we handle errors more globally so we can chain calls
// or return something more useful like the number of bytes written?
void sb_append_char(str_builder_t *self, char c) {
    stream_write_char(self->stream, c);
}

void sb_append(str_builder_t *self, char *text) {
    stream_write_strn(self->stream, text, STR_BUILDER_TEXT_SANITY_LEN, false);
}

void sb_appendf(str_builder_t *self, char *format, ...) {
    va_list valist;
    va_start(valist, format);
    stream_write_strv(self->stream, false, format, valist);
    va_end(valist);
}

void sb_appendv(str_builder_t *self, char *format, va_list valist) {
    stream_write_strv(self->stream, false, format, valist);
}

void sb_append_line(str_builder_t *self, char *text) {
    stream_write_strn(self->stream, text, STR_BUILDER_TEXT_SANITY_LEN, false);
    stream_write_strln(self->stream, NEWLINE_STR, sizeof(NEWLINE_STR), STR_BUILDER_TEXT_SANITY_LEN, false);
}

void sb_append_linef(str_builder_t *self, char *format, ...) {
    va_list valist;
    va_start(valist, format);
    stream_write_strv(self->stream, false, format, valist);
    stream_write_strln(self->stream, NEWLINE_STR, sizeof(NEWLINE_STR), STR_BUILDER_TEXT_SANITY_LEN, false);
    va_end(valist);
}

code_t sb_fill(str_builder_t *self, char c) {
    return stream_fill(self->stream, c);
}

code_t sb_fill_from(str_builder_t *self, char c, len_t pos) {
    return stream_fill_from(self->stream, c, pos);
}

code_t sb_fill_chunk(str_builder_t *self, char c, len_t size) {
    return stream_fill_chunk(self->stream, c, size);
}

code_t sb_fill_chunk_at(str_builder_t *self, char c, len_t pos, len_t size) {
    return stream_fill_chunk_at(self->stream, c, pos, size);
}

void sb_insert(str_builder_t *self, len_t index, char *text);
void sb_insertf(str_builder_t *self, len_t index, char *format, ...);
void sb_remove_first(str_builder_t *self, char *pattern);
void sb_remove_last(str_builder_t *self, char *pattern);
void sb_remove_all(str_builder_t *self, char *pattern);
void sb_replace_first(str_builder_t *self, char *pattern, char *replacement);
void sb_replace_last(str_builder_t *self, char *pattern, char *replacement);
void sb_replace_all(str_builder_t *self, char *pattern, char *replacement);
void sb_remove(str_builder_t *self, len_t index, len_t len);

code_t sb_set_pos(str_builder_t *self, len_t index) {
    if (self->stream->can_seek(self->stream, STREAM_CHANNEL_ANY)) {
        return self->stream->set_pos(self->stream, STREAM_CHANNEL_ANY, index);
    } else {
        return error(CODE_STREAM_NOT_SEEKABLE, "stream is not seekable");
    }
}

index_t sb_get_pos(str_builder_t *self) {
    if (self->stream->can_seek(self->stream, STREAM_CHANNEL_ANY)) {
        return self->stream->get_pos(self->stream, STREAM_CHANNEL_ANY);
    } else {
        error(CODE_STREAM_NOT_SEEKABLE, "stream is not seekable");
        return 0;
    }
}

len_t sb_get_len(str_builder_t *self) {
    if (self->stream->can_seek(self->stream, STREAM_CHANNEL_ANY)) {
        return self->stream->get_len(self->stream, STREAM_CHANNEL_ANY);
    } else {
        error(CODE_STREAM_NOT_SEEKABLE, "stream is not seekable");
        return 0;
    }
}

code_t sb_clear(str_builder_t *self) {
    try_fail(stream_fill(self->stream, '\0'));
    return sb_set_pos(self, 0);
}

code_t sb_to_str(str_builder_t *self, char **pstr) {
    if (self->stream->can_seek(self->stream, STREAM_CHANNEL_READ)) {
        return self->stream->seek(self->stream, STREAM_CHANNEL_READ, 0, (void **)pstr);
    // TODO: try reading stream instead? can't really rewind it though
    // } else if (self->stream->can_read(self->stream)) {
    //     blob_t buf;
    //     blob_init(&buf, )
    //     self->stream->read_to_end()
    } else {
        return CODE_STREAM_NOT_SEEKABLE;
    }
}

void sb_finish(str_builder_t *self) {
    stream_write_char(self->stream, '\0');
}

void sb_dispose(str_builder_t *self) {
    // TODO: stream->dispose()?
}





/********* String buffer, taken from JSON implementation *********/

// typedef struct
// {
// 	char *cur;
// 	char *end;
// 	char *start;
// } SB;

// static void sb_init(SB *sb)
// {
// 	sb->start = (char*) malloc(17);
// 	if (sb->start == NULL)
// 		out_of_memory();
// 	sb->cur = sb->start;
// 	sb->end = sb->start + 16;
// }

// /* sb and need may be evaluated multiple times. */
/*
#define sb_need(sb, need) do {                  \
		if ((sb)->end - (sb)->cur < (need))     \
			sb_grow(sb, need);                  \
	} while (0)
*/

// static void sb_grow(SB *sb, int need)
// {
// 	size_t length = sb->cur - sb->start;
// 	size_t alloc = sb->end - sb->start;
	
// 	do {
// 		alloc *= 2;
// 	} while (alloc < length + need);
	
// 	sb->start = (char*) realloc(sb->start, alloc + 1);
// 	if (sb->start == NULL)
// 		out_of_memory();
// 	sb->cur = sb->start + length;
// 	sb->end = sb->start + alloc;
// }

// static void sb_put(SB *sb, const char *bytes, int count)
// {
// 	sb_need(sb, count);
// 	memcpy(sb->cur, bytes, count);
// 	sb->cur += count;
// }

/*
#define sb_putc(sb, c) do {         \
		if ((sb)->cur >= (sb)->end) \
			sb_grow(sb, 1);         \
		*(sb)->cur++ = (c);         \
	} while (0)
*/

// static void sb_puts(SB *sb, const char *str)
// {
// 	sb_put(sb, str, strlen(str));
// }

// static char *sb_finish(SB *sb)
// {
// 	*sb->cur = 0;
// 	assert(sb->start <= sb->cur && strlen(sb->start) == (size_t)(sb->cur - sb->start));
// 	return sb->start;
// }

// static void sb_free(SB *sb)
// {
// 	free(sb->start);
// }
