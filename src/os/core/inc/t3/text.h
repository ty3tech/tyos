#pragma once


#include "t3/core.h"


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


// Besides UTF-8, the following encodings are explicitly listed in the HTML standard itself, with reference to the Encoding Standard
// ISO-8859-2
// ISO-8859-7
// ISO-8859-8
// Windows-874[a]
// Windows-1250
// Windows-1251
// Windows-1252[b]
// Windows-1254[c]
// Windows-1255
// Windows-1256
// Windows-1257
// Windows-1258
// GB 18030[d]
// Big5[e]
// Shift JIS[f]
// ISO-2022-JP[g]
// EUC-KR[h]
// UTF-16BE[i]
// UTF-16LE[j]
// x-user-defined[k]