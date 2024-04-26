#include "t3/io/stream.h"


void stream_init(stream_t *stream) {
    stream->impl = NULL;
    stream->input = NULL;
    stream->output = NULL;
    stream->read_byte = NULL;
    stream->write_byte = NULL;
    stream->read = &stream_read;
    stream->write = &stream_write;
    stream->caps = STREAM_CAPS_READ | STREAM_CAPS_WRITE;
}