#include "sok_bytecode.h"

#include <assert.h>
#include <stddef.h>

static SokBytecodeValidationResult validate(const SokBytecodeProgram *program) {
    return sok_bytecode_validate(program);
}

int main(void) {
    const SokBytecodeConstant constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "name", 4U } },
        { .type = SOK_BC_NUMBER, .as.number = 42.0 }
    };
    const SokBytecodeInstruction code[] = {
        { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation locations[] = {
        { 1U, 1U, "tulis 42", 8U },
        { 1U, 1U, "tulis 42", 8U },
        { 0U, 0U, NULL, 0U }
    };
    SokBytecodeProgram program = {
        SOK_BYTECODE_FORMAT_VERSION,
        constants, 2U, code, 3U, NULL, 0U, locations, 3U
    };
    assert(validate(&program).code == SOK_BC_VALID);

    SokBytecodeProgram bad = program;
    bad.version++;
    assert(validate(&bad).code == SOK_BC_UNSUPPORTED_VERSION);
    bad = program; bad.instructions = NULL;
    assert(validate(&bad).code == SOK_BC_INVALID_TABLE);
    bad = program; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_INVALID_SOURCE_MAP);

    const SokBytecodeInstruction bad_constant[] = {
        { SOK_BC_CONST, 99U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation two_locations[] = {
        {1U, 1U, "tulis 42", 8U}, {0U, 0U, NULL, 0U}
    };
    bad = program; bad.instructions = bad_constant; bad.instruction_count = 2U;
    bad.source_map = two_locations; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_INVALID_OPERAND);

    const SokBytecodeInstruction bad_jump[] = {
        { SOK_BC_JUMP, 9U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    bad = program; bad.instructions = bad_jump; bad.instruction_count = 2U;
    bad.source_map = two_locations; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_INVALID_TARGET);

    const SokBytecodeInstruction unknown[] = {
        { (SokBytecodeOpcode)999, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    bad = program; bad.instructions = unknown; bad.instruction_count = 2U;
    bad.source_map = two_locations; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_INVALID_OPCODE);

    const SokBytecodeInstruction bad_name[] = {
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    bad = program; bad.instructions = bad_name; bad.instruction_count = 2U;
    bad.source_map = two_locations; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_INVALID_OPERAND);

    const SokBytecodePrototype prototypes[] = {
        { 1U, NULL, 0U, 0U, 2U }
    };
    const SokBytecodeInstruction make_closure[] = {
        { SOK_BC_MAKE_FUNCTION, 4U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    bad = program; bad.instructions = make_closure; bad.instruction_count = 2U;
    bad.source_map = two_locations; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_INVALID_OPERAND);

    bad = program; bad.prototypes = prototypes; bad.prototype_count = 1U;
    assert(validate(&bad).code == SOK_BC_INVALID_PROTOTYPE);

    const SokBytecodeInstruction underflow[] = {
        { SOK_BC_POP, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    bad = program; bad.instructions = underflow; bad.instruction_count = 2U;
    bad.source_map = two_locations; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_STACK_UNDERFLOW);

    const SokBytecodeConstant branch_constants[] = {
        { .type = SOK_BC_BOOL, .as.boolean = true },
        { .type = SOK_BC_NUMBER, .as.number = 1.0 }
    };
    const SokBytecodeInstruction mismatched_join[] = {
        { SOK_BC_CONST, 0U, 0U },
        { SOK_BC_JUMP_IF_FALSE, 5U, 0U },
        { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_JUMP, 5U, 0U },
        { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation six_locations[] = {
        {1U,1U,"x",1U},{1U,1U,"x",1U},{1U,1U,"x",1U},
        {1U,1U,"x",1U},{1U,1U,"x",1U},{0U,0U,NULL,0U}
    };
    bad = program; bad.constants = branch_constants; bad.constant_count = 2U;
    bad.instructions = mismatched_join; bad.instruction_count = 6U;
    bad.source_map = six_locations; bad.source_map_count = 6U;
    assert(validate(&bad).code == SOK_BC_STACK_MISMATCH);

    const SokBytecodeConstant function_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "fungsi", 6U } },
        { .type = SOK_BC_STRING, .as.string = { "x", 1U } }
    };
    const uint32_t function_parameters[] = { 1U };
    const SokBytecodePrototype valid_prototype[] = {
        { 0U, function_parameters, 1U, 1U, 5U }
    };
    const SokBytecodeInstruction function_program[] = {
        { SOK_BC_JUMP, 5U, 0U },
        { SOK_BC_ENTER_SCOPE, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U },
        { SOK_BC_RETURN, 0U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U },
        { SOK_BC_MAKE_FUNCTION, 0U, 0U },
        { SOK_BC_DEFINE, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation eight_locations[] = {
        {1U,1U,"fn",2U},{1U,1U,"fn",2U},{1U,1U,"fn",2U},
        {1U,1U,"fn",2U},{1U,1U,"fn",2U},{1U,1U,"fn",2U},
        {1U,1U,"fn",2U},{0U,0U,NULL,0U}
    };
    bad = program; bad.constants = function_constants; bad.constant_count = 2U;
    bad.instructions = function_program; bad.instruction_count = 8U;
    bad.prototypes = valid_prototype; bad.prototype_count = 1U;
    bad.source_map = eight_locations; bad.source_map_count = 8U;
    assert(validate(&bad).code == SOK_BC_VALID);

    const SokBytecodeInstruction cross_function_jump[] = {
        { SOK_BC_JUMP, 5U, 0U },
        { SOK_BC_JUMP, 5U, 0U },
        { SOK_BC_RETURN, 0U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation six_fn_locations[] = {
        {1U,1U,"fn",2U},{1U,1U,"fn",2U},{1U,1U,"fn",2U},
        {1U,1U,"fn",2U},{1U,1U,"fn",2U},{0U,0U,NULL,0U}
    };
    const SokBytecodePrototype crossing_prototype[] = {
        { 0U, NULL, 0U, 1U, 5U }
    };
    bad = program; bad.constants = function_constants; bad.constant_count = 2U;
    bad.instructions = cross_function_jump; bad.instruction_count = 6U;
    bad.prototypes = crossing_prototype; bad.prototype_count = 1U;
    bad.source_map = six_fn_locations; bad.source_map_count = 6U;
    assert(validate(&bad).code == SOK_BC_INVALID_CONTROL_FLOW);
    return 0;
}
