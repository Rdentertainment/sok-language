#ifndef SOK_BYTE_BUFFER_H
#define SOK_BYTE_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SOK_BYTE_BUFFER_MAX_SIZE ((size_t)67108864U)

typedef struct SokByteBuffer SokByteBuffer;

typedef enum {
    SOK_BYTE_BUFFER_OK = 0,
    SOK_BYTE_BUFFER_INVALID_ARGUMENT,
    SOK_BYTE_BUFFER_INVALID_BYTE,
    SOK_BYTE_BUFFER_OUT_OF_BOUNDS,
    SOK_BYTE_BUFFER_RESOURCE_LIMIT,
    SOK_BYTE_BUFFER_ALLOCATION_FAILURE
} SokByteBufferCode;

/* Creates an empty buffer with one owned reference. */
SokByteBufferCode sok_byte_buffer_new(SokByteBuffer **out);
/* Adds an owned reference to the same mutable buffer. */
SokByteBufferCode sok_byte_buffer_retain(SokByteBuffer *buffer);
/* Releases one owned reference; NULL is accepted. */
void sok_byte_buffer_release(SokByteBuffer *buffer);
/* Returns the current exact byte length. */
SokByteBufferCode sok_byte_buffer_length(const SokByteBuffer *buffer,
                                         size_t *out);
/* Reads one byte using a zero-based index. */
SokByteBufferCode sok_byte_buffer_get(const SokByteBuffer *buffer,
                                      size_t index, uint8_t *out);
/* Appends one byte (0..255); failure never changes the buffer. */
SokByteBufferCode sok_byte_buffer_append(SokByteBuffer *buffer,
                                         uint32_t byte);
/* Appends an exact byte range atomically; failure leaves the buffer unchanged. */
SokByteBufferCode sok_byte_buffer_append_bytes(SokByteBuffer *buffer,
                                               const uint8_t *bytes,
                                               size_t length);
/* Makes an independent copy with one owned reference. */
SokByteBufferCode sok_byte_buffer_clone(const SokByteBuffer *buffer,
                                        SokByteBuffer **out);

#ifdef __cplusplus
}
#endif

#endif
