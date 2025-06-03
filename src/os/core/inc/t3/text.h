#pragma once


#include "t3/core.h"
#include "t3/stream.h"
#include "t3/bin.h"
#include "t3/str.h"



typedef enum {
    TEXT_STORE_TYPE_NONE,
    TEXT_STORE_TYPE_BUF,
    TEXT_STORE_TYPE_STREAM,
    TEXT_STORE_TYPE_STR_BUILDER,
    TEXT_STORE_TYPE_CUSTOM,
} text_store_type_t;

typedef struct {
    text_store_type_t type;
    bool is_allocated;
    union {
        ibuf_t *buf;
        stream_t *stream;
        str_builder_t *sb;
    };
} text_store_t;

#define TEXT_STORE_NONE() ((text_store_t){ .type = TEXT_STORE_TYPE_NONE, .buf = NULL, .is_allocated = false })
#define TEXT_STORE_BUF(_buf, _is_allocated) ((text_store_t){ .type = TEXT_STORE_TYPE_BUF, .buf = _buf, .is_allocated = _is_allocated })
#define TEXT_STORE_STREAM(_stream, _is_allocated) ((text_store_t){ .type = TEXT_STORE_TYPE_STREAM, .stream = _stream, .is_allocated = _is_allocated })
#define TEXT_STORE_STR_BUILDER(_sb, _is_allocated) ((text_store_t){ .type = TEXT_STORE_TYPE_STR_BUILDER, .sb = _sb, .is_allocated = _is_allocated })

// https://www.iana.org/assignments/character-sets/character-sets.xhtml
// https://www.w3schools.com/html/html_charset.asp
// https://en.wikipedia.org/wiki/List_of_information_system_character_sets

typedef enum {
    TEXT_CHARSET_UNKNOWN,
    TEXT_CHARSET_ASCII,
    TEXT_CHARSET_ECMA6,
    TEXT_CHARSET_ECMA48,
    TEXT_CHARSET_UNICODE,
} text_charset_t;

typedef enum {
    TEXT_ENCODING_UNKNOWN,
    TEXT_ENCODING_ASCII,
    TEXT_ENCODING_ISO_8859_1,
    TEXT_ENCODING_ISO_8859_2,
    TEXT_ENCODING_ISO_8859_7,
    TEXT_ENCODING_ISO_8859_8,
    TEXT_ENCODING_ISO_8859_15,
    TEXT_ENCODING_UTF8,
    TEXT_ENCODING_UTF16,
    TEXT_ENCODING_UTF32,
    TEXT_ENCODING_WINDOWS_1250,
    TEXT_ENCODING_WINDOWS_1251,
    TEXT_ENCODING_WINDOWS_1252, // ANSI
    TEXT_ENCODING_WINDOWS_1254,
    TEXT_ENCODING_WINDOWS_1255,
    TEXT_ENCODING_WINDOWS_1256,
    TEXT_ENCODING_WINDOWS_1257,
    TEXT_ENCODING_WINDOWS_1258,
} text_encoding_t;



void text_store_init(text_store_t *store, text_store_type_t type, void *storage, bool is_allocated);
void text_store_stream(text_store_t *store, stream_t *stream, bool is_allocated);
void text_store_sb(text_store_t *store, str_builder_t *sb, bool is_allocated);
void text_store_buf(text_store_t *store, ibuf_t *buf, bool is_allocated);
code_t text_store_to_buf(text_store_t *store, ibuf_t *pbuf);
code_t text_store_to_stream(text_store_t *store, stream_t *pstream);
code_t text_store_to_sb(text_store_t *store, str_builder_t *psb);
void text_store_dispose(text_store_t *store);




/********* UNICODE/UTF8 *********/
typedef uint16_t char16_t;
typedef uint32_t char32_t;
typedef char32_t uchar_t;

int utf8_validate_cz(const char *s);
bool utf8_validate(const char *s);
int utf8_read_char(const char *s, char32_t *out);
int utf8_write_char(char32_t unicode, char *out);
bool utf8_from_surrogate_pair(uint16_t uc, uint16_t lc, char32_t *unicode);
void utf8_to_surrogate_pair(char32_t unicode, uint16_t *uc, uint16_t *lc);
