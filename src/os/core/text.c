#include "t3/text.h"



void text_store_stream(text_store_t *store, stream_t *stream, bool is_allocated) {
    store->type = TEXT_STORE_TYPE_STREAM;
    store->stream = stream;
    store->is_allocated = is_allocated;
}

void text_store_sb(text_store_t *store, str_builder_t *sb, bool is_allocated) {
    store->type = TEXT_STORE_TYPE_STR_BUILDER;
    store->sb = sb;
    store->is_allocated = is_allocated;
}

void text_store_buf(text_store_t *store, ibuf_t *buf, bool is_allocated) {
    store->type = TEXT_STORE_TYPE_BUF;
    store->buf = buf;
    store->is_allocated = is_allocated;
}

void text_store_init(text_store_t *store, text_store_type_t type, void *storage, bool is_allocated) {
    store->type = type;
    if (type == TEXT_STORE_TYPE_BUF) {
        text_store_buf(store, storage, is_allocated);
    } else if (type == TEXT_STORE_TYPE_STREAM) {
        text_store_stream(store, storage, is_allocated);
    } else if (type == TEXT_STORE_TYPE_STR_BUILDER) {
        text_store_sb(store, storage, is_allocated);
    } else if (type == TEXT_STORE_TYPE_CUSTOM) {
        store->buf = storage;
        store->type = TEXT_STORE_TYPE_CUSTOM;
        store->is_allocated = is_allocated;
    } else {
        if (storage != NULL) {
            if (is_allocated) {
                error(CODE_INVALID_ARGS, "text store type %i does not use allocated storage", type);
            } else {
                warn("text store type %i does not use storage", type);
            }
        }
        store->buf = NULL;
        store->type = TEXT_STORE_TYPE_NONE;
        store->is_allocated = false;
    }
}

code_t text_store_to_buf(text_store_t *store, ibuf_t *pbuf) {
    stream_t *stream = NULL;

    if (store->type == TEXT_STORE_TYPE_BUF) {
        pbuf = store->buf;
    } else if (store->type == TEXT_STORE_TYPE_STREAM) {
        stream = store->stream;
    } else if (store->type == TEXT_STORE_TYPE_STR_BUILDER) {
        stream = store->sb->stream;
    } else if (store->type == TEXT_STORE_TYPE_CUSTOM) {
        return error(CODE_UNIMPLEMENTED, "custom text store to buf not implemented");
    } else {
        return error(CODE_INVALID_ARGS, "text store type %i does not use storage", store->type);
    }

    if (stream != NULL) { 
        if (stream->can_seek(stream, STREAM_CHANNEL_ANY)) {
            // TODO: not sure which channel to use here, could end up grabbing the wrong data
            // if the stream has separate read/write buffers...
            if (stream->input != stream->output) {
                warn("text_store_to_buf: stream input and output buffers are not the same, grabbing any buffer");
            }
            return stream->seek(stream, STREAM_CHANNEL_ANY, 0, (void **)&pbuf);
        } else {
            return error(CODE_STREAM_NOT_SEEKABLE, "stream is not seekable");
        }
    }
    
    return CODE_SUCCESS;
}

code_t text_store_to_stream(text_store_t *store, stream_t *pstream) {
    if (store->type == TEXT_STORE_TYPE_BUF) {
        bin_stream_init(pstream, store->buf, NULL, DATABOUNDS_EXPAND);
    } else if (store->type == TEXT_STORE_TYPE_STREAM) {
        pstream = store->stream;
    } else if (store->type == TEXT_STORE_TYPE_STR_BUILDER) {
        pstream = store->sb->stream;
    } else if (store->type == TEXT_STORE_TYPE_CUSTOM) {
        return error(CODE_UNIMPLEMENTED, "custom text store to stream not implemented");
    } else {
        return error(CODE_INVALID_ARGS, "text store type %i does not use storage", store->type);
    }
    return CODE_SUCCESS;
}

code_t text_store_to_sb(text_store_t *store, str_builder_t *psb) {
    if (store->type == TEXT_STORE_TYPE_BUF) {
        stream_t *stream = mem->alloc(sizeof(stream_t));
        bin_stream_init(stream, store->buf, NULL, DATABOUNDS_EXPAND);
        sb_init(psb, stream);
        return CODE_ALLOCATED;
    } else if (store->type == TEXT_STORE_TYPE_STREAM) {
        sb_init(psb, store->stream);
    } else if (store->type == TEXT_STORE_TYPE_STR_BUILDER) {
        psb = store->sb;
    } else if (store->type == TEXT_STORE_TYPE_CUSTOM) {
        return error(CODE_UNIMPLEMENTED, "custom text store to str builder not implemented");
    } else {
        return error(CODE_INVALID_ARGS, "text store type %i does not use storage", store->type);
    }
    return CODE_SUCCESS;
}

void text_store_dispose(text_store_t *store) {
    if (store->is_allocated) {
        if (store->type == TEXT_STORE_TYPE_BUF) {
            ibuf_dispose(store->buf);
        } else if (store->type == TEXT_STORE_TYPE_STREAM) {
            // TODO: stream_dispose()? and/or stream->dispose()?
            // stream_dispose(store->stream);
            error(CODE_UNIMPLEMENTED, "stream dispose not implemented");
        } else if (store->type == TEXT_STORE_TYPE_STR_BUILDER) {
            sb_dispose(store->sb);
        } else if (store->type == TEXT_STORE_TYPE_STR_BUILDER) {
            error(CODE_UNIMPLEMENTED, "custom text store dispose not implemented");
        } else {
            warn("text store is not initialized, or has no type set");
        }
    }
}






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

/*
 * Validate a single UTF-8 character starting at @s.
 * The string must be null-terminated.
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
int utf8_validate_cz(const char *s) {
	unsigned char c = *s++;
	
	if (c <= 0x7F) {        /* 00..7F */
		return 1;
	} else if (c <= 0xC1) { /* 80..C1 */
		/* Disallow overlong 2-byte sequence. */
		return 0;
	} else if (c <= 0xDF) { /* C2..DF */
		/* Make sure subsequent byte is in the range 0x80..0xBF. */
		if (((unsigned char)*s++ & 0xC0) != 0x80)
			return 0;
		
		return 2;
	} else if (c <= 0xEF) { /* E0..EF */
		/* Disallow overlong 3-byte sequence. */
		if (c == 0xE0 && (unsigned char)*s < 0xA0)
			return 0;
		
		/* Disallow U+D800..U+DFFF. */
		if (c == 0xED && (unsigned char)*s > 0x9F)
			return 0;
		
		/* Make sure subsequent bytes are in the range 0x80..0xBF. */
		if (((unsigned char)*s++ & 0xC0) != 0x80)
			return 0;
		if (((unsigned char)*s++ & 0xC0) != 0x80)
			return 0;
		
		return 3;
	} else if (c <= 0xF4) { /* F0..F4 */
		/* Disallow overlong 4-byte sequence. */
		if (c == 0xF0 && (unsigned char)*s < 0x90)
			return 0;
		
		/* Disallow codepoints beyond U+10FFFF. */
		if (c == 0xF4 && (unsigned char)*s > 0x8F)
			return 0;
		
		/* Make sure subsequent bytes are in the range 0x80..0xBF. */
		if (((unsigned char)*s++ & 0xC0) != 0x80)
			return 0;
		if (((unsigned char)*s++ & 0xC0) != 0x80)
			return 0;
		if (((unsigned char)*s++ & 0xC0) != 0x80)
			return 0;
		
		return 4;
	} else {                /* F5..FF */
		return 0;
	}
}

/* Validate a null-terminated UTF-8 string. */
bool utf8_validate(const char *s) {
	int len;
	
	for (; *s != 0; s += len) {
		len = utf8_validate_cz(s);
		if (len == 0)
			return false;
	}
	
	return true;
}

/*
 * Read a single UTF-8 character starting at @s,
 * returning the length, in bytes, of the character read.
 *
 * This function assumes input is valid UTF-8,
 * and that there are enough characters in front of @s.
 */
int utf8_read_char(const char *s, char32_t *out) {
	const unsigned char *c = (const unsigned char*) s;
	
	assert(utf8_validate_cz(s));

	if (c[0] <= 0x7F) {
		/* 00..7F */
		*out = c[0];
		return 1;
	} else if (c[0] <= 0xDF) {
		/* C2..DF (unless input is invalid) */
		*out = ((char32_t)c[0] & 0x1F) << 6 |
			((char32_t)c[1] & 0x3F);
		return 2;
	} else if (c[0] <= 0xEF) {
		/* E0..EF */
		*out = ((char32_t)c[0] &  0xF) << 12 |
			((char32_t)c[1] & 0x3F) << 6  |
			((char32_t)c[2] & 0x3F);
		return 3;
	} else {
		/* F0..F4 (unless input is invalid) */
		*out = ((char32_t)c[0] &  0x7) << 18 |
			((char32_t)c[1] & 0x3F) << 12 |
			((char32_t)c[2] & 0x3F) << 6  |
			((char32_t)c[3] & 0x3F);
		return 4;
	}
}

/*
 * Write a single UTF-8 character to @s,
 * returning the length, in bytes, of the character written.
 *
 * @unicode must be U+0000..U+10FFFF, but not U+D800..U+DFFF.
 *
 * This function will write up to 4 bytes to @out.
 */
int utf8_write_char(char32_t unicode, char *out) {
	unsigned char *o = (unsigned char*) out;
	
	assert(unicode <= 0x10FFFF && !(unicode >= 0xD800 && unicode <= 0xDFFF));

	if (unicode <= 0x7F) {
		/* U+0000..U+007F */
		*o++ = unicode;
		return 1;
	} else if (unicode <= 0x7FF) {
		/* U+0080..U+07FF */
		*o++ = 0xC0 | unicode >> 6;
		*o++ = 0x80 | (unicode & 0x3F);
		return 2;
	} else if (unicode <= 0xFFFF) {
		/* U+0800..U+FFFF */
		*o++ = 0xE0 | unicode >> 12;
		*o++ = 0x80 | (unicode >> 6 & 0x3F);
		*o++ = 0x80 | (unicode & 0x3F);
		return 3;
	} else {
		/* U+10000..U+10FFFF */
		*o++ = 0xF0 | unicode >> 18;
		*o++ = 0x80 | (unicode >> 12 & 0x3F);
		*o++ = 0x80 | (unicode >> 6 & 0x3F);
		*o++ = 0x80 | (unicode & 0x3F);
		return 4;
	}
}

/*
 * Compute the Unicode codepoint of a UTF-16 surrogate pair.
 *
 * @uc should be 0xD800..0xDBFF, and @lc should be 0xDC00..0xDFFF.
 * If they aren't, this function returns false.
 */
bool utf8_from_surrogate_pair(uint16_t uc, uint16_t lc, char32_t *unicode) {
	if (uc >= 0xD800 && uc <= 0xDBFF && lc >= 0xDC00 && lc <= 0xDFFF) {
		*unicode = 0x10000 + ((((char32_t)uc & 0x3FF) << 10) | (lc & 0x3FF));
		return true;
	} else {
		return false;
	}
}

/*
 * Construct a UTF-16 surrogate pair given a Unicode codepoint.
 *
 * @unicode must be U+10000..U+10FFFF.
 */
void utf8_to_surrogate_pair(char32_t unicode, uint16_t *uc, uint16_t *lc) {
	char32_t n;
	
	assert(unicode >= 0x10000 && unicode <= 0x10FFFF);
	
	n = unicode - 0x10000;
	*uc = ((n >> 10) & 0x3FF) | 0xD800;
	*lc = (n & 0x3FF) | 0xDC00;
}
