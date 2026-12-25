
#include "sok_bytecode.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    static const char x[] = "x";
    static const char module[] = "module";
    static const char plus[] = "+";
    static const char item[] = "item";
    static const char function_name[] = "f";
    const SokBytecodeConstant constants[] = {
        { .type = SOK_BC_STRING, .as.string = { x, sizeof(x) - 1U } },
        { .type = SOK_BC_STRING, .as.string = { module, sizeof(module) - 1U } },
        { .type = SOK_BC_NULL },
        { .type = SOK_BC_BOOL, .as.boolean = true },
        { .type = SOK_BC_STRING, .as.string = { plus, sizeof(plus) - 1U } },
        { .type = SOK_BC_STRING, .as.string = { item, sizeof(item) - 1U } },
        { .type = SOK_BC_STRING, .as.string = { function_name, sizeof(function_name) - 1U } }
    };
    const SokBytecodeInstruction instructions[] = {
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_DEFINE, 0U, 0U },
        { SOK_BC_LOAD, 0U, 0U },
        { SOK_BC_DUP, 0U, 0U },
        { SOK_BC_TO_BOOL, 0U, 0U },
        { SOK_BC_NOT, 0U, 0U },
        { SOK_BC_NEG, 0U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_ENTER_SCOPE, 0U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_BINARY, 4U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_BUILD_LIST, 1U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_BUILD_DICT, 1U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_GET_INDEX, 0U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_STORE_INDEX, 0U, 0U },
        { SOK_BC_MAKE_FUNCTION, 0U, 0U },
        { SOK_BC_CALL, 0U, 0U },
        { SOK_BC_POP, 0U, 0U },
        { SOK_BC_CONST, 3U, 0U },
        { SOK_BC_JUMP_IF_FALSE, 35U, 0U },
        { SOK_BC_CONST, 3U, 0U },
        { SOK_BC_JUMP_IF_TRUE, 37U, 0U },
        { SOK_BC_JUMP, 38U, 0U },
        { SOK_BC_IMPORT, 1U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_ITER_START, 0U, 0U },
        { SOK_BC_ITER_NEXT, 5U, 44U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U },
        { SOK_BC_JUMP, 41U, 0U },
        { SOK_BC_HALT, 0U, 0U },
        { SOK_BC_CONST, 2U, 0U },
        { SOK_BC_RETURN, 0U, 0U }
    };
    const SokBytecodePrototype prototypes[] = {
        { 6U, NULL, 0U, 45U, 47U }
    };
    const SokBytecodeSourceLocation source_map[] = {
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U },
        { 0U, 0U, NULL, 0U }
    };
    const SokBytecodeProgram program = {
        SOK_BYTECODE_FORMAT_VERSION, constants, 7U, instructions, 47U,
        prototypes, 1U, source_map, 47U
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
