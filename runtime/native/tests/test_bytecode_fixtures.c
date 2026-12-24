#include "sok_bytecode.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *name;
    SokBytecodeCodecCode expected;
} Fixture;

static int hex_value(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

static uint8_t *read_hex_fixture(const char *name, size_t *out_length) {
    char path[256];
    FILE *file;
    long file_length;
    char *text;
    uint8_t *bytes;
    size_t count = 0U;

    assert(snprintf(path, sizeof path, "../../fixtures/sokbc-v2/%s", name) > 0);
    file = fopen(path, "rb");
    assert(file != NULL);
    assert(fseek(file, 0L, SEEK_END) == 0);
    file_length = ftell(file);
    assert(file_length >= 0L);
    assert(fseek(file, 0L, SEEK_SET) == 0);
    text = (char *)malloc((size_t)file_length + 1U);
    assert(text != NULL);
    assert(fread(text, 1U, (size_t)file_length, file) == (size_t)file_length);
    assert(fclose(file) == 0);
    while (file_length > 0L &&
           (text[file_length - 1L] == '\n' || text[file_length - 1L] == '\r')) {
        file_length--;
    }
    assert((file_length % 2L) == 0L);
    text[file_length] = '\0';

    bytes = (uint8_t *)malloc((size_t)file_length / 2U);
    assert(bytes != NULL);
    for (long i = 0L; i < file_length; i += 2L) {
        int high = hex_value((unsigned char)text[i]);
        int low = hex_value((unsigned char)text[i + 1L]);
        assert(high >= 0 && low >= 0);
        bytes[count++] = (uint8_t)((high << 4) | low);
    }
    free(text);
    *out_length = count;
    return bytes;
}

int main(void) {
    static const Fixture valid[] = {
        { "valid-minimal.hex", SOK_BC_CODEC_OK },
        { "valid-prototype.hex", SOK_BC_CODEC_OK }
    };
    static const Fixture invalid[] = {
        { "invalid-magic.hex", SOK_BC_CODEC_INVALID_FORMAT },
        { "unsupported-version.hex", SOK_BC_CODEC_UNSUPPORTED_VERSION },
        { "unknown-constant-tag.hex", SOK_BC_CODEC_INVALID_FORMAT },
        { "invalid-number-kind.hex", SOK_BC_CODEC_INVALID_FORMAT },
        { "truncated-header.hex", SOK_BC_CODEC_TRUNCATED },
        { "truncated-string-payload.hex", SOK_BC_CODEC_TRUNCATED },
        { "truncated-instruction-table.hex", SOK_BC_CODEC_TRUNCATED },
        { "truncated-source-map-payload.hex", SOK_BC_CODEC_TRUNCATED },
        { "invalid-source-map-column.hex", SOK_BC_CODEC_INVALID_PROGRAM },
        { "invalid-constant-operand.hex", SOK_BC_CODEC_INVALID_PROGRAM },
        { "unknown-opcode.hex", SOK_BC_CODEC_INVALID_PROGRAM },
        { "trailing-byte.hex", SOK_BC_CODEC_TRAILING_DATA },
        { "invalid-boolean-payload.hex", SOK_BC_CODEC_INVALID_FORMAT },
        { "invalid-operand-b.hex", SOK_BC_CODEC_INVALID_PROGRAM },
        { "invalid-prototype-name.hex", SOK_BC_CODEC_INVALID_PROGRAM },
        { "invalid-prototype-parameter.hex", SOK_BC_CODEC_INVALID_PROGRAM },
        { "invalid-prototype-empty-range.hex", SOK_BC_CODEC_INVALID_PROGRAM },
        { "invalid-prototype-end-bound.hex", SOK_BC_CODEC_INVALID_PROGRAM }
    };

    for (size_t i = 0U; i < sizeof valid / sizeof valid[0]; i++) {
        size_t length = 0U;
        uint8_t *bytes = read_hex_fixture(valid[i].name, &length);
        SokBytecodeCodecResult result = { SOK_BC_CODEC_INVALID_ARGUMENT, 0U };
        SokBytecodeImage *image = sok_bytecode_decode(bytes, length, &result);
        assert(image != NULL);
        assert(result.code == valid[i].expected);
        sok_bytecode_image_release(image);
        free(bytes);
    }
    for (size_t i = 0U; i < sizeof invalid / sizeof invalid[0]; i++) {
        size_t length = 0U;
        uint8_t *bytes = read_hex_fixture(invalid[i].name, &length);
        SokBytecodeCodecResult result = { SOK_BC_CODEC_INVALID_ARGUMENT, 0U };
        SokBytecodeImage *image = sok_bytecode_decode(bytes, length, &result);
        assert(image == NULL);
        assert(result.code == invalid[i].expected);
        free(bytes);
    }
    return 0;
}
