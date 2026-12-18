#pragma once

#include "t3/core.h"
#include "t3/stream.h"

// TODO: any way this stuff can live in the io lib?


typedef struct __stream_provider {
    stream_t*(*get_stream)(struct __stream_provider* provider);
    stream_type_t stream_type;
    void *impl;
} stream_provider_t;


// NPF_VISIBILITY int npf_streamf(stream_t *stream, bool terminate, const char *format, ...);
// NPF_VISIBILITY int npf_nstreamf(stream_t *stream, bool terminate, len_t streamsz, const char *format, ...);
// NPF_VISIBILITY int npf_vstreamf(stream_t *stream, bool terminate, char const *format, va_list vlist);
// NPF_VISIBILITY int npf_vnstreamf(stream_t *stream, bool terminate, len_t streamsz, char const *format, va_list vlist);
// code_t npf_begin_stream(npf_bufputc_ctx_t *bufputc_ctx, npf_cnt_putc_ctx_t *pc_cnt, stream_t *stream, len_t streamsz);




code_t stream_init(stream_t *self, stream_config_t *cfg);
bool stream_can_read(stream_t *stream);
bool stream_can_write(stream_t *stream);
bool stream_can_seek(stream_t *stream, stream_channel_t channel);
bool stream_can_flush(stream_t *stream);
bool stream_can_erase(stream_t *stream);
vlen_t stream_get_size(stream_t *stream, stream_channel_t channel);
code_t stream_claim(stream_t *self, void *owner);
code_t stream_release(stream_t *self, void *owner);
code_t stream_auto_detect_caps(stream_t *self, bool update_caps, bool update_supported_events);
// TODO: change writes to return vlen_t indicating the number of bytes actually written, or error
code_t stream_write(stream_t *stream, void *pdata, len_t size);
vlen_t stream_remaining(stream_t *stream, stream_channel_t channel);
code_t stream_write_char(stream_t *stream, char c);
code_t stream_write_byte(stream_t *stream, byte_t b);
code_t stream_write_str(stream_t *stream, const char *str, bool terminate);
code_t stream_write_strl(stream_t *stream, const char *str, len_t str_len, bool terminate);
code_t stream_write_strn(stream_t *stream, const char *str, int max_len, bool terminate);
code_t stream_write_strln(stream_t *stream, const char *str, int str_len, int max_len, bool terminate);
code_t stream_write_strf(stream_t *stream, bool terminate, const char *str, ...);
code_t stream_write_strv(stream_t *stream, bool terminate, const char *str, va_list valist);
vlen_t stream_read(stream_t *stream, void *pdata, len_t size);
vlen_t stream_read_to_end(stream_t *stream, ibuf_t *dest);
code_t stream_erase(stream_t *stream, len_t pos, len_t size);
code_t stream_clear(stream_t *stream);
code_t stream_set_pos(stream_t *stream, stream_channel_t channel, len_t pos);
vlen_t stream_copy(stream_t *src, stream_t *dest, len_t src_offset, len_t dest_offset, len_t size);
vlen_t stream_copy_all(stream_t *src, stream_t *dest);
code_t stream_fill(stream_t *stream, char c);
code_t stream_fill_from(stream_t *stream, char c, len_t pos);
code_t stream_fill_chunk(stream_t *stream, char c, len_t size);
code_t stream_fill_chunk_at(stream_t *stream, char c, len_t pos, len_t size);
code_t stream_dispose(stream_t *stream);
/**
 * Tell a stream that nothing more will be written to it. Its readers still get what is
 * in it, then it is ended (stream_is_ended).
 * @return CODE_UNSUPPORTED for a stream that can't be closed
 */
code_t stream_close(stream_t *stream);
/**
 * True once a closed stream has been read to its end: a read that returns 0 then means
 * "there will never be more", not "nothing right now".
 */
bool stream_is_ended(stream_t *stream);
