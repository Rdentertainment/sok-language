#include "sok_bytecode.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    static const char name[] = "name";
    const SokBytecodeConstant constants[] = {
        { .type = SOK_BC_STRING, .as.string = { name, 4U } },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 42.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = 42.0 }
    };
    const SokBytecodeInstruction instructions[] = {
        { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 2U, 1U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation source_map[] = {
        { 1U, 1U, NULL, 0U },
        { 1U, 1U, NULL, 0U },
        { 1U, 1U, NULL, 0U },
        { 1U, 1U, NULL, 0U },
        { 0U, 0U, NULL, 0U }
    };
    const SokBytecodeProgram program = {
        SOK_BYTECODE_FORMAT_VERSION, constants, 3U, instructions, 5U,
        NULL, 0U, source_map, 5U
    };
    uint8_t *bytes = NULL;
    size_t length = 0U;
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
