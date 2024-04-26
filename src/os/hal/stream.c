#include "t3/hal/stream.h"


/// @brief Overridable function to write_byte a sequence of bytes to a stream
/// @return Number of bytes written, or negative error code
__attribute__((weak)) int stream_write(stream_t *stream, byte_t *buf, unsigned int len) {
    int ret = 0;
    int written = 0;
    for (unsigned int i = 0; i < len; i++) {
        ret = stream->write_byte(stream, buf[i]);
        if (ret < 0) {
            return ret;
        } else if (ret == 0) {
            // assume stream can write no more?
            return written;
        } else {
            written += ret;
        }
    }
    return written;
}


/// @brief Overridable function to read_byte a single byte from a stream
/// @return Number of bytes read, or negative error code
__attribute__((weak)) int stream_read(stream_t *stream, byte_t *buf, unsigned int len) {
    int ret = 0;
    int read = 0;
    for (unsigned int i = 0; i < len; i++) {
        ret = stream->read_byte(stream);
        if (ret < 0) {
            return ret;
        } else if (ret == 0) {
            // assume stream can read no more?
            return read;
        } else {
            buf[i] = ret;
            read += ret;
        }
    }
    return read;
}

