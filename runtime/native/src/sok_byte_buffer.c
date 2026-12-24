#include "sok_byte_buffer.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

struct SokByteBuffer {
    size_t length;
    size_t capacity;
    size_t references;
    uint8_t *bytes;
};

static bool valid_buffer(const SokByteBuffer *buffer) {
    return buffer != NULL && buffer->references != 0U &&
           buffer->length <= buffer->capacity &&
           buffer->capacity <= SOK_BYTE_BUFFER_MAX_SIZE &&
           (buffer->capacity == 0U || buffer->bytes != NULL);
}

SokByteBufferCode sok_byte_buffer_new(SokByteBuffer **out) {
    if (out == NULL) return SOK_BYTE_BUFFER_INVALID_ARGUMENT;
    *out = NULL;
    SokByteBuffer *buffer = (SokByteBuffer *)calloc(1U, sizeof(*buffer));
    if (buffer == NULL) return SOK_BYTE_BUFFER_ALLOCATION_FAILURE;
    buffer->references = 1U;
    *out = buffer;
    return SOK_BYTE_BUFFER_OK;
}

SokByteBufferCode sok_byte_buffer_retain(SokByteBuffer *buffer) {
    if (!valid_buffer(buffer)) return SOK_BYTE_BUFFER_INVALID_ARGUMENT;
    if (buffer->references == SIZE_MAX)
        return SOK_BYTE_BUFFER_RESOURCE_LIMIT;
    buffer->references++;
    return SOK_BYTE_BUFFER_OK;
}

void sok_byte_buffer_release(SokByteBuffer *buffer) {
    if (buffer == NULL || buffer->references == 0U) return;
    buffer->references--;
    if (buffer->references == 0U) {
        free(buffer->bytes);
        buffer->bytes = NULL;
        free(buffer);
    }
}

SokByteBufferCode sok_byte_buffer_length(const SokByteBuffer *buffer,
                                         size_t *out) {
    if (!valid_buffer(buffer) || out == NULL)
        return SOK_BYTE_BUFFER_INVALID_ARGUMENT;
    *out = buffer->length;
    return SOK_BYTE_BUFFER_OK;
}

SokByteBufferCode sok_byte_buffer_get(const SokByteBuffer *buffer,
                                      size_t index, uint8_t *out) {
    if (!valid_buffer(buffer) || out == NULL)
        return SOK_BYTE_BUFFER_INVALID_ARGUMENT;
    if (index >= buffer->length) return SOK_BYTE_BUFFER_OUT_OF_BOUNDS;
    *out = buffer->bytes[index];
    return SOK_BYTE_BUFFER_OK;
}

SokByteBufferCode sok_byte_buffer_append(SokByteBuffer *buffer,
                                         uint32_t byte) {
    if (!valid_buffer(buffer)) return SOK_BYTE_BUFFER_INVALID_ARGUMENT;
    if (byte > UINT8_MAX) return SOK_BYTE_BUFFER_INVALID_BYTE;
    if (buffer->length == SOK_BYTE_BUFFER_MAX_SIZE)
        return SOK_BYTE_BUFFER_RESOURCE_LIMIT;

    if (buffer->length == buffer->capacity) {
        size_t capacity = buffer->capacity == 0U ? 16U : buffer->capacity;
        if (capacity > SOK_BYTE_BUFFER_MAX_SIZE / 2U)
            capacity = SOK_BYTE_BUFFER_MAX_SIZE;
        else
            capacity *= 2U;
        if (capacity <= buffer->capacity ||
            capacity > SOK_BYTE_BUFFER_MAX_SIZE)
            return SOK_BYTE_BUFFER_RESOURCE_LIMIT;
        uint8_t *bytes = (uint8_t *)realloc(buffer->bytes, capacity);
        if (bytes == NULL) return SOK_BYTE_BUFFER_ALLOCATION_FAILURE;
        buffer->bytes = bytes;
        buffer->capacity = capacity;
    }

    buffer->bytes[buffer->length] = (uint8_t)byte;
    buffer->length++;
    return SOK_BYTE_BUFFER_OK;
}

SokByteBufferCode sok_byte_buffer_append_bytes(SokByteBuffer *buffer,
                                               const uint8_t *bytes,
                                               size_t length) {
    if (!valid_buffer(buffer) || (length != 0U && bytes == NULL))
        return SOK_BYTE_BUFFER_INVALID_ARGUMENT;
    if (length > SOK_BYTE_BUFFER_MAX_SIZE - buffer->length)
        return SOK_BYTE_BUFFER_RESOURCE_LIMIT;
    if (length == 0U) return SOK_BYTE_BUFFER_OK;
    size_t needed = buffer->length + length;
    if (needed > buffer->capacity) {
        size_t capacity = buffer->capacity == 0U ? 16U : buffer->capacity;
        while (capacity < needed) {
            if (capacity > SOK_BYTE_BUFFER_MAX_SIZE / 2U) {
                capacity = SOK_BYTE_BUFFER_MAX_SIZE;
                break;
            }
            capacity *= 2U;
        }
        if (capacity < needed || capacity > SOK_BYTE_BUFFER_MAX_SIZE)
            return SOK_BYTE_BUFFER_RESOURCE_LIMIT;
        uint8_t *grown = (uint8_t *)realloc(buffer->bytes, capacity);
        if (grown == NULL) return SOK_BYTE_BUFFER_ALLOCATION_FAILURE;
        buffer->bytes = grown;
        buffer->capacity = capacity;
    }
    memcpy(buffer->bytes + buffer->length, bytes, length);
    buffer->length = needed;
    return SOK_BYTE_BUFFER_OK;
}

SokByteBufferCode sok_byte_buffer_clone(const SokByteBuffer *buffer,
                                        SokByteBuffer **out) {
    if (!valid_buffer(buffer) || out == NULL)
        return SOK_BYTE_BUFFER_INVALID_ARGUMENT;
    *out = NULL;
    SokByteBuffer *copy = (SokByteBuffer *)calloc(1U, sizeof(*copy));
    if (copy == NULL) return SOK_BYTE_BUFFER_ALLOCATION_FAILURE;
    copy->references = 1U;
    if (buffer->length != 0U) {
        copy->bytes = (uint8_t *)malloc(buffer->length);
        if (copy->bytes == NULL) {
            free(copy);
            return SOK_BYTE_BUFFER_ALLOCATION_FAILURE;
        }
        memcpy(copy->bytes, buffer->bytes, buffer->length);
        copy->length = buffer->length;
        copy->capacity = buffer->length;
    }
    *out = copy;
    return SOK_BYTE_BUFFER_OK;
}
