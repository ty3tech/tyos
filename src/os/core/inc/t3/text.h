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





/*
 * Unicode helper functions
 *
 * These are taken from the ccan/charset module and customized a bit.
 * Putting them here means the compiler can (choose to) inline them,
 * and it keeps ccan/json from having a dependency.
 */

/*
 * Type for Unicode codepoints.
 * We need our own because wchar_t might be 16 bits.
 */

/********* UNICODE/UTF8 *********/
typedef uint16_t char16_t;
typedef uint32_t char32_t;
typedef char32_t uchar_t;



/*
 * Validate a single UTF-8 character starting at @s.
 * The string does not need to be null-terminated.
 *
 * If it's valid, return its length (1 thru 4).
 * If it's invalid or clipped, return 0.
 *
 * This function implements the syntax given in RFC3629, which is
 * the same as that given in The Unicode Standard, Version 6.0.
 *
 * It has the following properties:
 *
 *  * All codepoints U+0000..U+10FFFF may be encoded,
 *    except for U+D800..U+DFFF, which are reserved
 *    for UTF-16 surrogate pair encoding.
 *  * UTF-8 byte sequences longer than 4 bytes are not permitted,
 *    as they exceed the range of Unicode.
 *  * The sixty-six Unicode "non-characters" are permitted
 *    (namely, U+FDD0..U+FDEF, U+xxFFFE, and U+xxFFFF).
 */
int utf8_validate_cz(const char *s);
/* 
 * Validate a null-terminated UTF-8 string. 
 */
bool utf8_validate(const char *s);
/*
 * Read a single UTF-8 character starting at @s,
 * returning the length, in bytes, of the character read.
 *
 * This function assumes input is valid UTF-8,
 * and that there are enough characters in front of @s.
 */
int utf8_read_char(const char *s, char32_t *out);
/*
 * Write a single UTF-8 character to @s,
 * returning the length, in bytes, of the character written.
 *
 * @unicode must be U+0000..U+10FFFF, but not U+D800..U+DFFF.
 *
 * This function will write up to 4 bytes to @out.
 */
int utf8_write_char(char32_t unicode, char *out);
/*
 * Compute the Unicode codepoint of a UTF-16 surrogate pair.
 *
 * @uc should be 0xD800..0xDBFF, and @lc should be 0xDC00..0xDFFF.
 * If they aren't, this function returns false.
 */
bool utf8_from_surrogate_pair(uint16_t uc, uint16_t lc, char32_t *unicode);
/*
 * Construct a UTF-16 surrogate pair given a Unicode codepoint.
 *
 * @unicode must be U+10000..U+10FFFF.
 */
void utf8_to_surrogate_pair(char32_t unicode, uint16_t *uc, uint16_t *lc);

/*
 * Compute the display length (number if visible characters) of a null-terminated UTF-8 string.
 *
 * @max_len: If positive, limits the number of bytes to consider from the string.
 *           If negative, limits the number of visible characters to count.
 *           If zero, the display length will expect a terminated string.
 * @out_bytes: If non-NULL, will be set to the number of bytes processed from the string.
 * 
 * This function assumes input is valid UTF-8.
 */
int utf8_display_length(const char *s, int max_len, int *out_bytes);
/*
 * Extract a substring of a UTF-8 string, starting at the specified character index 
 * and spanning up to @max_chars visible characters, or until a null terminator is encountered.
 *
 * @dst: The destination buffer where the extracted substring will be stored. 
 *            If NULL, the function will not write any output but will still 
 *            return the number of characters that would have been extracted.
 * @src: The source UTF-8 string from which to extract the substring.
 * @start: The starting character index within the source string from which to begin extraction.
 * @max_chars: If positive, the maximum number of visible characters to extract.
 *            If negative, the maximum number of bytes to extract.
 *            If zero, extract all characters until the null terminator.
 * 
 * Returns the number of visible characters extracted, or a negative value on error.
 *
 * This function assumes input is valid UTF-8.
 */
int utf8_extract(char *dst, const char *src, int start, int max_chars);