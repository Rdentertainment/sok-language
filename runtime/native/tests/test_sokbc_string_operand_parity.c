#include "sok_bytecode.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    static const char x[] = "x";
    static const char mod[] = "mod";
    static const char plus[] = "+";
    static const char item[] = "item";
    const SokBytecodeConstant constants[] = {
        { .type = SOK_BC_STRING, .as.string = { x, sizeof(x) - 1U } },
        { .type = SOK_BC_STRING, .as.string = { mod, sizeof(mod) - 1U } },
        { .type = SOK_BC_NULL },
        { .type = SOK_BC_STRING, .as.string = { plus, sizeof(plus) - 1U } },
        { .type = SOK_BC_STRING, .as.string = { item, sizeof(item) - 1U } }
    };
    const SokBytecodeInstruction instructions[] = {
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_DEFINE, 0U, 0U },
        { SOK_BC_LOAD, 0U, 0U },
        { SOK_BC_STORE, 0U, 0U },
        { SOK_BC_IMPORT, 1U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_BINARY, 3U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_ITER_START, 0U, 0U },
        { SOK_BC_ITER_NEXT, 4U, 13U },
        { SOK_BC_HALT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation source_map[] = {
        {0U,0U,NULL,0U},{0U,0U,NULL,0U},{0U,0U,NULL,0U},{0U,0U,NULL,0U},
        {0U,0U,NULL,0U},{0U,0U,NULL,0U},{0U,0U,NULL,0U},{0U,0U,NULL,0U},
        {0U,0U,NULL,0U},{0U,0U,NULL,0U},{0U,0U,NULL,0U},{0U,0U,NULL,0U},
        {0U,0U,NULL,0U},{0U,0U,NULL,0U}
    };
    const SokBytecodeProgram program = {
        SOK_BYTECODE_FORMAT_VERSION, constants, 5U, instructions, 14U,
        NULL, 0U, source_map, 14U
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
