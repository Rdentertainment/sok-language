#include "sok_byte_buffer.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>

int main(void) {
    SokByteBuffer *buffer = NULL;
    assert(sok_byte_buffer_new(&buffer) == SOK_BYTE_BUFFER_OK);
    assert(buffer != NULL);

    size_t length = 99U;
    assert(sok_byte_buffer_length(buffer, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == 0U);
    uint8_t ignored = 0U;
    assert(sok_byte_buffer_get(buffer, 0U, &ignored) ==
           SOK_BYTE_BUFFER_OUT_OF_BOUNDS);

    /* Preserve all byte values, including NUL and invalid UTF-8. */
    static const uint32_t bytes[] = {0U, 1U, 127U, 128U, 254U, 255U, 0xC3U, 0x28U};
    for (size_t i = 0U; i < sizeof bytes / sizeof bytes[0]; i++)
        assert(sok_byte_buffer_append(buffer, bytes[i]) == SOK_BYTE_BUFFER_OK);
    assert(sok_byte_buffer_length(buffer, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == sizeof bytes / sizeof bytes[0]);
    for (size_t i = 0U; i < length; i++) {
        uint8_t value = 0U;
        assert(sok_byte_buffer_get(buffer, i, &value) == SOK_BYTE_BUFFER_OK);
        assert(value == (uint8_t)bytes[i]);
    }

    uint8_t unchanged = 42U;
    assert(sok_byte_buffer_get(buffer, length, &unchanged) ==
           SOK_BYTE_BUFFER_OUT_OF_BOUNDS);
    assert(unchanged == 42U);
    assert(sok_byte_buffer_append(buffer, 256U) == SOK_BYTE_BUFFER_INVALID_BYTE);
    assert(sok_byte_buffer_length(buffer, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == sizeof bytes / sizeof bytes[0]);

    /* Multi-byte append is exact and atomic on validation errors. */
    static const uint8_t range[] = {0x00U, 0x80U, 0xffU, 0x28U};
    assert(sok_byte_buffer_append_bytes(buffer, range, sizeof(range)) ==
           SOK_BYTE_BUFFER_OK);
    assert(sok_byte_buffer_length(buffer, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == sizeof bytes / sizeof bytes[0] + sizeof range);
    for (size_t i = 0U; i < sizeof range; i++) {
        uint8_t value = 0U;
        assert(sok_byte_buffer_get(buffer,
               sizeof bytes / sizeof bytes[0] + i, &value) ==
               SOK_BYTE_BUFFER_OK);
        assert(value == range[i]);
    }
    assert(sok_byte_buffer_append_bytes(buffer, NULL, 1U) ==
           SOK_BYTE_BUFFER_INVALID_ARGUMENT);
    assert(sok_byte_buffer_length(buffer, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == 12U);

    /* Retained aliases observe mutation of the same storage. */
    assert(sok_byte_buffer_retain(buffer) == SOK_BYTE_BUFFER_OK);
    SokByteBuffer *alias = buffer;
    assert(sok_byte_buffer_append(alias, 17U) == SOK_BYTE_BUFFER_OK);
    assert(sok_byte_buffer_length(buffer, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == 13U);

    /* Clone is independent from the original shared object. */
    SokByteBuffer *clone = NULL;
    assert(sok_byte_buffer_clone(buffer, &clone) == SOK_BYTE_BUFFER_OK);
    assert(sok_byte_buffer_append(buffer, 18U) == SOK_BYTE_BUFFER_OK);
    assert(sok_byte_buffer_length(clone, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == 13U);
    assert(sok_byte_buffer_length(buffer, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == 14U);

    sok_byte_buffer_release(alias);
    assert(sok_byte_buffer_length(buffer, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == 14U);
    sok_byte_buffer_release(buffer);
    sok_byte_buffer_release(clone);
    sok_byte_buffer_release(NULL);

    /* Exercise the exact 64 MiB ceiling and prove rejection is atomic. */
    SokByteBuffer *maximum = NULL;
    assert(sok_byte_buffer_new(&maximum) == SOK_BYTE_BUFFER_OK);
    for (size_t i = 0U; i < SOK_BYTE_BUFFER_MAX_SIZE; i++)
        assert(sok_byte_buffer_append(maximum, (uint32_t)(i & 0xffU)) ==
               SOK_BYTE_BUFFER_OK);
    assert(sok_byte_buffer_length(maximum, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == SOK_BYTE_BUFFER_MAX_SIZE);
    assert(sok_byte_buffer_append(maximum, 0U) ==
           SOK_BYTE_BUFFER_RESOURCE_LIMIT);
    assert(sok_byte_buffer_length(maximum, &length) == SOK_BYTE_BUFFER_OK);
    assert(length == SOK_BYTE_BUFFER_MAX_SIZE);
    sok_byte_buffer_release(maximum);

    assert(sok_byte_buffer_new(NULL) == SOK_BYTE_BUFFER_INVALID_ARGUMENT);
    assert(sok_byte_buffer_length(NULL, &length) ==
           SOK_BYTE_BUFFER_INVALID_ARGUMENT);
    return 0;
}
