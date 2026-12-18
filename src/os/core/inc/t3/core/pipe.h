#pragma once


#include "t3/core/stream.h"


/*
 * A pipe: a stream that one side writes and another side reads, with a fixed buffer in
 * between. It is what connects two processes, or a terminal to the input of a process.
 * See docs/runtime-modules.md.
 *
 * Different from bin_stream (core/bin.c), which is a block of data with a position that
 * can be read again and sought in. A pipe is a queue: what is read is gone, it can be
 * empty, it can be full, and it can end.
 *
 * Rules:
 * - Nothing waits. A read returns what is there (0 if nothing). A write that does not fit
 *   as a whole writes nothing and returns CODE_INSUFFICIENT_SPACE, which is not a
 *   failure: try again on the next update. So a single write can't be larger than the
 *   pipe.
 * - The writer calls stream_close when it is done. Readers get what is left, after that
 *   stream_is_ended is true and reads return 0 for good.
 * - When the reader is gone (pipe_stream_close_read), writes fail with
 *   CODE_STREAM_NOT_WRITABLE. That is how a writer learns that nobody listens any more.
 * - Not safe between cores or from an interrupt: reader and writer must run on the same
 *   core in task context.
 */
typedef struct {
    // first member: a pipe_stream_t* is used as a stream_t*
    stream_t stream;
    byte_t *buf;
    len_t size;
    // index of the oldest byte, and how many bytes are in the pipe
    len_t head;
    len_t count;
    bool write_closed;
    bool read_closed;
    bool owns_buf;
    // bytes of writes that were turned away because they did not fit, since the reset
    len_t refused;
} pipe_stream_t;

/**
 * @buf: memory for the pipe, or NULL to allocate @size bytes
 */
code_t pipe_stream_init(pipe_stream_t *self, void *buf, len_t size);
// the reader is gone: what is in the pipe is dropped and writes fail from now on
void pipe_stream_close_read(pipe_stream_t *self);
// empty the pipe and open both ends again
void pipe_stream_reset(pipe_stream_t *self);
void pipe_stream_dispose(pipe_stream_t *self);
