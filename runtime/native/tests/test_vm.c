#include "sok_vm.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

typedef struct {
    SokValue values[8];
    size_t count;
} OutputBuffer;

static void capture(void *context, SokValue value) {
    OutputBuffer *buffer = (OutputBuffer *)context;
    assert(buffer->count < 8U);
    buffer->values[buffer->count++] = value;
}

int main(void) {
    SokRuntime *runtime = sok_runtime_new();
    assert(runtime != NULL);

    const SokBytecodeConstant constants[] = {
        { .type = SOK_BC_NUMBER, .as.number = 42.0 },
        { .type = SOK_BC_STRING, .as.string = { "SOK", 3U } },
        { .type = SOK_BC_BOOL, .as.boolean = false },
        { .type = SOK_BC_NUMBER, .as.number = 5.0 }
    };
    const SokBytecodeInstruction code[] = {
        { SOK_BC_CONST, 0U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 1U, 0U }, { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 2U, 0U }, { SOK_BC_NOT, 0U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_CONST, 3U, 0U }, { SOK_BC_NEG, 0U, 0U },
        { SOK_BC_PRINT, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation locations[] = {
        {1U,1U,"tulis 42",8U},{1U,1U,"tulis 42",8U},
        {2U,1U,"tulis SOK",9U},{2U,1U,"tulis SOK",9U},
        {3U,1U,"tulis teu salah",15U},{3U,1U,"tulis teu salah",15U},
        {3U,1U,"tulis teu salah",15U},{4U,1U,"tulis -5",8U},
        {4U,1U,"tulis -5",8U},{4U,1U,"tulis -5",8U},{0U,0U,NULL,0U}
    };
    const SokBytecodeProgram program = {
        SOK_BYTECODE_FORMAT_VERSION, constants, 4U, code, 11U,
        NULL, 0U, locations, 11U
    };
    OutputBuffer output = {{{0}}, 0U};
    SokVMResult result = sok_vm_execute(runtime, &program, capture, &output);
    assert(result.code == SOK_VM_OK);
    assert(output.count == 4U);
    double number = 0.0;
    bool boolean = false;
    const char *bytes = NULL;
    size_t length = 0U;
    assert(sok_value_as_number(output.values[0], &number) && number == 42.0);
    assert(sok_value_as_string(output.values[1], &bytes, &length));
    assert(length == 3U && memcmp(bytes, "SOK", 3U) == 0);
    assert(sok_value_as_bool(output.values[2], &boolean) && boolean);
    assert(sok_value_as_number(output.values[3], &number) && number == -5.0);

    assert(sok_runtime_object_count(runtime) == 1U);
    assert(sok_gc_collect(runtime) == 1U);
    assert(sok_runtime_object_count(runtime) == 0U);

    const SokBytecodeInstruction malformed_code[] = {
        { SOK_BC_POP, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation malformed_locations[] = {
        {1U,1U,"pop",3U},{0U,0U,NULL,0U}
    };
    const SokBytecodeProgram malformed = {
        SOK_BYTECODE_FORMAT_VERSION, NULL, 0U, malformed_code, 2U,
        NULL, 0U, malformed_locations, 2U
    };
    result = sok_vm_execute(runtime, &malformed, NULL, NULL);
    assert(result.code == SOK_VM_INVALID_BYTECODE);
    assert(result.validation_code == SOK_BC_STACK_UNDERFLOW);

    sok_runtime_destroy(runtime);
    return 0;
}
