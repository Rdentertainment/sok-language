#include "sok_bytecode.h"

#include <limits.h>

static SokBytecodeValidationResult result(SokBytecodeValidationCode code,
                                          size_t offset) {
    SokBytecodeValidationResult value = { code, offset };
    return value;
}

static bool string_constant(const SokBytecodeProgram *program, uint32_t index) {
    const SokBytecodeConstant *constant;
    if ((size_t)index >= program->constant_count) return false;
    constant = &program->constants[index];
    return constant->type == SOK_BC_STRING &&
           (constant->as.string.bytes != NULL || constant->as.string.length == 0U);
}

static bool valid_constant(const SokBytecodeConstant *constant) {
    if (constant->type == SOK_BC_NULL || constant->type == SOK_BC_BOOL ||
        constant->type == SOK_BC_NUMBER) return true;
    if (constant->type == SOK_BC_STRING)
        return constant->as.string.bytes != NULL || constant->as.string.length == 0U;
    return false;
}

SokBytecodeValidationResult sok_bytecode_validate(const SokBytecodeProgram *program) {
    if (program == NULL) return result(SOK_BC_INVALID_ARGUMENT, 0U);
    if (program->version != SOK_BYTECODE_FORMAT_VERSION)
        return result(SOK_BC_UNSUPPORTED_VERSION, 0U);
    if (program->constant_count > 0U && program->constants == NULL)
        return result(SOK_BC_INVALID_TABLE, 0U);
    if (program->instruction_count == 0U || program->instructions == NULL)
        return result(SOK_BC_INVALID_TABLE, 0U);
    if (program->prototype_count > 0U && program->prototypes == NULL)
        return result(SOK_BC_INVALID_TABLE, 0U);
    if (program->source_map_count != program->instruction_count ||
        (program->source_map_count > 0U && program->source_map == NULL))
        return result(SOK_BC_INVALID_SOURCE_MAP, 0U);

    for (size_t i = 0U; i < program->constant_count; i++)
        if (!valid_constant(&program->constants[i]))
            return result(SOK_BC_INVALID_CONSTANT, i);

    for (size_t i = 0U; i < program->prototype_count; i++) {
        const SokBytecodePrototype *prototype = &program->prototypes[i];
        if (!string_constant(program, prototype->name_constant) ||
            prototype->start >= prototype->end ||
            prototype->end > program->instruction_count ||
            (prototype->parameter_count > 0U && prototype->parameter_constants == NULL))
            return result(SOK_BC_INVALID_PROTOTYPE, prototype->start);
        for (size_t p = 0U; p < prototype->parameter_count; p++) {
            if (!string_constant(program, prototype->parameter_constants[p]))
                return result(SOK_BC_INVALID_PROTOTYPE, prototype->start);
            for (size_t q = 0U; q < p; q++)
                if (prototype->parameter_constants[p] == prototype->parameter_constants[q])
                    return result(SOK_BC_INVALID_PROTOTYPE, prototype->start);
        }
    }

    for (size_t i = 0U; i < program->instruction_count; i++) {
        const SokBytecodeInstruction *instruction = &program->instructions[i];
        bool valid = true;
        switch (instruction->opcode) {
        case SOK_BC_HALT: case SOK_BC_PRINT: case SOK_BC_POP:
        case SOK_BC_ENTER_SCOPE: case SOK_BC_EXIT_SCOPE: case SOK_BC_DUP:
        case SOK_BC_TO_BOOL: case SOK_BC_NOT: case SOK_BC_NEG:
        case SOK_BC_GET_INDEX: case SOK_BC_STORE_INDEX: case SOK_BC_ITER_START:
        case SOK_BC_RETURN:
            valid = instruction->a == 0U && instruction->b == 0U;
            break;
        case SOK_BC_CONST:
            valid = (size_t)instruction->a < program->constant_count &&
                    instruction->b == 0U;
            break;
        case SOK_BC_LOAD: case SOK_BC_STORE: case SOK_BC_BINARY:
            valid = string_constant(program, instruction->a) && instruction->b == 0U;
            break;
        case SOK_BC_DEFINE:
            valid = string_constant(program, instruction->a) &&
                    instruction->b <= 1U;
            break;
        case SOK_BC_MAKE_FUNCTION:
            valid = (size_t)instruction->a < program->prototype_count &&
                    instruction->b == 0U;
            break;
        case SOK_BC_JUMP_IF_FALSE: case SOK_BC_JUMP_IF_TRUE: case SOK_BC_JUMP:
            if ((size_t)instruction->a >= program->instruction_count)
                return result(SOK_BC_INVALID_TARGET, i);
            valid = instruction->b == 0U;
            break;
        case SOK_BC_BUILD_LIST:
        case SOK_BC_BUILD_DICT:
        case SOK_BC_CALL:
            valid = instruction->b == 0U;
            break;
        case SOK_BC_ITER_NEXT:
            if ((size_t)instruction->b >= program->instruction_count)
                return result(SOK_BC_INVALID_TARGET, i);
            valid = string_constant(program, instruction->a);
            break;
        default:
            return result(SOK_BC_INVALID_OPCODE, i);
        }
        if (!valid) return result(SOK_BC_INVALID_OPERAND, i);
        if ((program->source_map[i].source_line == NULL &&
             program->source_map[i].source_line_length != 0U) ||
            (program->source_map[i].line == 0U &&
             program->source_map[i].column != 0U))
            return result(SOK_BC_INVALID_SOURCE_MAP, i);
        if (program->source_map[i].line != 0U &&
            program->source_map[i].column == 0U)
            return result(SOK_BC_INVALID_SOURCE_MAP, i);
    }
    return result(SOK_BC_VALID, 0U);
}
