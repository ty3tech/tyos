#include "t3/hal/stream.h"


/// @brief Overridable function to write_byte a sequence of bytes to a stream
/// @return Number of bytes written, or negative error code
__attribute__((weak)) int stream_write(stream_t *stream, bytes_t *data) {
    int ret = 0;
    int written = 0;
    for (unsigned int i = 0; i < data->size; i++) {
        ret = stream->write_byte(stream, data->buf[i]);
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
__attribute__((weak)) int stream_read(stream_t *stream, bytes_t *data) {
    code_t ret = 0;
    int read = 0;
    byte_t b = 0;
    for (unsigned int i = 0; i < data->size; i++) {
        ret = stream->read_byte(stream, &b);
        if (ret != CODE_SUCCESS) {
            return ret;
        // } else if (ret == 0) {
        //     // assume stream can read no more?
        //     return read;
        } else {
            data->buf[i] = ret;
            read += ret;
        }
    }
    return read;
}

