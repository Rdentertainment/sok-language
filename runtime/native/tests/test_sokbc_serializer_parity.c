#include "sok_bytecode.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    static const char demo[] = "demo";
    static const char arg[] = "arg";
    static const char source_1[] = "fungsi demo(arg) {";
    static const char source_2[] = "tulis \"é🌏\"";
    static const char source_3[] = "";
    static const char source_4[] = "balikeun kosong";
    static const char utf8[] = "é🌏";
    const SokBytecodeConstant constants[] = {
        { .type = SOK_BC_STRING, .as.string = { demo, sizeof(demo) - 1U } },
        { .type = SOK_BC_STRING, .as.string = { arg, sizeof(arg) - 1U } },
        { .type = SOK_BC_NULL },
        { .type = SOK_BC_BOOL, .as.boolean = true },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 42.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = 42.5 },
        { .type = SOK_BC_STRING, .as.string = { utf8, sizeof(utf8) - 1U } }
    };
    const SokBytecodeInstruction instructions[] = {
        { SOK_BC_HALT, 0U, 0U },
        { SOK_BC_CONST, 2U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 3U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 4U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 5U, 1U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 6U, 0U }, { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 2U, 0U }, { SOK_BC_RETURN, 0U, 0U }
    };
    const uint32_t parameters[] = { 1U };
    const SokBytecodePrototype prototypes[] = {
        { 0U, parameters, 1U, 1U, 13U }
    };
    const SokBytecodeSourceLocation source_map[] = {
        { 1U, 1U, source_1, sizeof(source_1) - 1U },
        { 2U, 1U, source_2, sizeof(source_2) - 1U },
        { 2U, 1U, source_2, sizeof(source_2) - 1U },
        { 3U, 1U, source_3, 0U },
        { 3U, 1U, source_3, 0U },
        { 2U, 7U, source_2, sizeof(source_2) - 1U },
        { 2U, 7U, source_2, sizeof(source_2) - 1U },
        { 2U, 7U, source_2, sizeof(source_2) - 1U },
        { 2U, 7U, source_2, sizeof(source_2) - 1U },
        { 2U, 7U, source_2, sizeof(source_2) - 1U },
        { 0U, 0U, NULL, 0U },
        { 4U, 1U, source_4, sizeof(source_4) - 1U },
        { 4U, 1U, source_4, sizeof(source_4) - 1U }
    };
    const SokBytecodeProgram program = {
        SOK_BYTECODE_FORMAT_VERSION, constants, 7U, instructions, 13U,
        prototypes, 1U, source_map, 13U
    };
    uint8_t *bytes = NULL;
    size_t length = 0U;
    assert(sok_bytecode_validate(&program).code == SOK_BC_VALID);
    assert(sok_bytecode_encode(&program, &bytes, &length).code == SOK_BC_CODEC_OK);
    for (size_t i = 0U; i < length; i++) {
        if (printf("%u\\n", (unsigned)bytes[i]) < 0) {
            free(bytes);
            return 1;
        }
    }
    free(bytes);
    return 0;
}
