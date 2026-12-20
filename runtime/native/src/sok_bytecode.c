#include "sok_bytecode.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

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


#define SOK_DEPTH_UNSEEN SIZE_MAX
#define SOK_MAIN_REGION SIZE_MAX

static size_t instruction_region(const SokBytecodeProgram *program, size_t offset) {
    for (size_t i = 0U; i < program->prototype_count; i++) {
        if (offset >= program->prototypes[i].start &&
            offset < program->prototypes[i].end) return i;
    }
    return SOK_MAIN_REGION;
}

static SokBytecodeValidationResult propagate_depth(
    const SokBytecodeProgram *program, size_t from, size_t target,
    size_t depth, size_t region, size_t *depths, size_t *queue,
    size_t *tail) {
    if (target >= program->instruction_count ||
        instruction_region(program, target) != region)
        return result(SOK_BC_INVALID_CONTROL_FLOW, from);
    if (depths[target] == SOK_DEPTH_UNSEEN) {
        depths[target] = depth;
        queue[(*tail)++] = target;
    } else if (depths[target] != depth) {
        return result(SOK_BC_STACK_MISMATCH, target);
    }
    return result(SOK_BC_VALID, 0U);
}

static SokBytecodeValidationResult analyze_entry(
    const SokBytecodeProgram *program, size_t entry,
    size_t *depths, size_t *queue) {
    size_t head = 0U, tail = 0U;
    size_t region = instruction_region(program, entry);
    if (depths[entry] != SOK_DEPTH_UNSEEN) return result(SOK_BC_VALID, 0U);
    depths[entry] = 0U;
    queue[tail++] = entry;

    while (head < tail) {
        size_t ip = queue[head++];
        size_t depth = depths[ip], required = 0U, next_depth = depth;
        const SokBytecodeInstruction *in = &program->instructions[ip];
        bool terminal = false, conditional = false;
        size_t branch_target = 0U;
        SokBytecodeValidationResult propagated;
        if (instruction_region(program, ip) != region)
            return result(SOK_BC_INVALID_CONTROL_FLOW, ip);

        switch (in->opcode) {
        case SOK_BC_IMPORT:
            break;
        case SOK_BC_HALT:
            if (region != SOK_MAIN_REGION || depth != 0U)
                return result(SOK_BC_INVALID_CONTROL_FLOW, ip);
            terminal = true;
            break;
        case SOK_BC_RETURN:
            if (region == SOK_MAIN_REGION || depth != 1U)
                return result(SOK_BC_INVALID_CONTROL_FLOW, ip);
            terminal = true;
            break;
        case SOK_BC_CONST: case SOK_BC_LOAD: case SOK_BC_MAKE_FUNCTION:
            if (depth == SIZE_MAX) return result(SOK_BC_INVALID_CONTROL_FLOW, ip);
            next_depth = depth + 1U;
            break;
        case SOK_BC_DEFINE: case SOK_BC_STORE: case SOK_BC_PRINT: case SOK_BC_POP:
        case SOK_BC_ITER_START:
            required = 1U;
            next_depth = depth - (depth >= required ? 1U : 0U);
            break;
        case SOK_BC_DUP:
            required = 1U;
            if (depth == SIZE_MAX) return result(SOK_BC_INVALID_CONTROL_FLOW, ip);
            next_depth = depth + 1U;
            break;
        case SOK_BC_TO_BOOL: case SOK_BC_NOT: case SOK_BC_NEG:
            required = 1U;
            break;
        case SOK_BC_JUMP:
            branch_target = in->a;
            conditional = true;
            terminal = true;
            break;
        case SOK_BC_JUMP_IF_FALSE: case SOK_BC_JUMP_IF_TRUE:
            required = 1U;
            next_depth = depth - (depth >= required ? 1U : 0U);
            branch_target = in->a;
            conditional = true;
            break;
        case SOK_BC_BINARY: case SOK_BC_GET_INDEX:
            required = 2U;
            next_depth = depth - (depth >= required ? 1U : 0U);
            break;
        case SOK_BC_STORE_INDEX:
            required = 3U;
            next_depth = depth - (depth >= required ? 3U : 0U);
            break;
        case SOK_BC_BUILD_LIST:
            required = (size_t)in->a;
            if (required == SIZE_MAX)
                return result(SOK_BC_INVALID_OPERAND, ip);
            next_depth = depth - (depth >= required ? required : 0U) + 1U;
            break;
        case SOK_BC_BUILD_DICT:
            required = (size_t)in->a;
            if (required > SIZE_MAX - required)
                return result(SOK_BC_INVALID_OPERAND, ip);
            required += required;
            next_depth = depth - (depth >= required ? required : 0U) + 1U;
            break;
        case SOK_BC_CALL:
            required = (size_t)in->a;
            if (required == SIZE_MAX)
                return result(SOK_BC_INVALID_OPERAND, ip);
            required++;
            next_depth = depth - (depth >= required ? required : 0U) + 1U;
            break;
        case SOK_BC_ITER_NEXT:
            branch_target = in->b;
            conditional = true;
            break;
        case SOK_BC_ENTER_SCOPE: case SOK_BC_EXIT_SCOPE:
            break;
        default:
            return result(SOK_BC_INVALID_OPCODE, ip);
        }

        if (depth < required) return result(SOK_BC_STACK_UNDERFLOW, ip);
        if (conditional) {
            propagated = propagate_depth(program, ip, branch_target, next_depth,
                                         region, depths, queue, &tail);
            if (propagated.code != SOK_BC_VALID) return propagated;
        }
        if (!terminal) {
            if (ip + 1U >= program->instruction_count)
                return result(SOK_BC_INVALID_CONTROL_FLOW, ip);
            propagated = propagate_depth(program, ip, ip + 1U, next_depth,
                                         region, depths, queue, &tail);
            if (propagated.code != SOK_BC_VALID) return propagated;
        }
    }
    return result(SOK_BC_VALID, 0U);
}

static SokBytecodeValidationResult validate_control_flow(
    const SokBytecodeProgram *program) {
    size_t *depths;
    size_t *queue;
    if (program->instruction_count > SIZE_MAX / sizeof(size_t))
        return result(SOK_BC_INVALID_TABLE, 0U);
    depths = (size_t *)malloc(program->instruction_count * sizeof(size_t));
    queue = (size_t *)malloc(program->instruction_count * sizeof(size_t));
    SokBytecodeValidationResult outcome = result(SOK_BC_VALID, 0U);
    if (depths == NULL || queue == NULL) {
        free(depths);
        free(queue);
        return result(SOK_BC_VALIDATION_OUT_OF_MEMORY, 0U);
    }
    for (size_t i = 0U; i < program->instruction_count; i++)
        depths[i] = SOK_DEPTH_UNSEEN;

    if (instruction_region(program, 0U) != SOK_MAIN_REGION) {
        outcome = result(SOK_BC_INVALID_CONTROL_FLOW, 0U);
        goto cleanup;
    }
    outcome = analyze_entry(program, 0U, depths, queue);
    if (outcome.code != SOK_BC_VALID) goto cleanup;

    for (size_t i = 0U; i < program->prototype_count; i++) {
        outcome = analyze_entry(program, program->prototypes[i].start, depths, queue);
        if (outcome.code != SOK_BC_VALID) goto cleanup;
    }

cleanup:
    free(depths);
    free(queue);
    return outcome;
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
        for (size_t other = 0U; other < i; other++) {
            const SokBytecodePrototype *previous = &program->prototypes[other];
            if (prototype->start < previous->end && previous->start < prototype->end)
                return result(SOK_BC_INVALID_PROTOTYPE, prototype->start);
        }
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
        case SOK_BC_IMPORT:
            valid = string_constant(program, instruction->a) && instruction->b == 0U;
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
    return validate_control_flow(program);
}


struct SokBytecodeImage {
    size_t references;
    SokBytecodeProgram program;
};

static void image_destroy(SokBytecodeImage *image) {
    if (image == NULL) return;
    SokBytecodeProgram *program = &image->program;
    if (program->constants != NULL) {
        SokBytecodeConstant *constants = (SokBytecodeConstant *)program->constants;
        for (size_t i = 0U; i < program->constant_count; i++)
            if (constants[i].type == SOK_BC_STRING)
                free((void *)constants[i].as.string.bytes);
    }
    if (program->prototypes != NULL) {
        SokBytecodePrototype *prototypes = (SokBytecodePrototype *)program->prototypes;
        for (size_t i = 0U; i < program->prototype_count; i++)
            free((void *)prototypes[i].parameter_constants);
    }
    if (program->source_map != NULL) {
        SokBytecodeSourceLocation *locations =
            (SokBytecodeSourceLocation *)program->source_map;
        for (size_t i = 0U; i < program->source_map_count; i++)
            free((void *)locations[i].source_line);
    }
    free((void *)program->constants);
    free((void *)program->instructions);
    free((void *)program->prototypes);
    free((void *)program->source_map);
    free(image);
}

static void *image_array_copy(const void *source, size_t count, size_t item_size) {
    void *copy;
    if (count == 0U) return NULL;
    if (source == NULL || item_size == 0U || count > SIZE_MAX / item_size)
        return NULL;
    copy = malloc(count * item_size);
    if (copy != NULL) memcpy(copy, source, count * item_size);
    return copy;
}

SokBytecodeImage *sok_bytecode_image_new(const SokBytecodeProgram *source) {
    SokBytecodeImage *image;
    SokBytecodeProgram *target;
    SokBytecodeValidationResult validation;
    if (source == NULL) return NULL;
    validation = sok_bytecode_validate(source);
    if (validation.code != SOK_BC_VALID) return NULL;

    image = (SokBytecodeImage *)calloc(1U, sizeof(*image));
    if (image == NULL) return NULL;
    image->references = 1U;
    target = &image->program;
    target->version = source->version;
    target->constant_count = source->constant_count;
    target->instruction_count = source->instruction_count;
    target->prototype_count = source->prototype_count;
    target->source_map_count = source->source_map_count;

    target->constants = (const SokBytecodeConstant *)image_array_copy(
        source->constants, source->constant_count, sizeof(SokBytecodeConstant));
    target->instructions = (const SokBytecodeInstruction *)image_array_copy(
        source->instructions, source->instruction_count, sizeof(SokBytecodeInstruction));
    target->prototypes = (const SokBytecodePrototype *)image_array_copy(
        source->prototypes, source->prototype_count, sizeof(SokBytecodePrototype));
    target->source_map = (const SokBytecodeSourceLocation *)image_array_copy(
        source->source_map, source->source_map_count, sizeof(SokBytecodeSourceLocation));

    if ((source->constant_count != 0U && target->constants == NULL) ||
        (source->instruction_count != 0U && target->instructions == NULL) ||
        (source->prototype_count != 0U && target->prototypes == NULL) ||
        (source->source_map_count != 0U && target->source_map == NULL)) {
        image_destroy(image);
        return NULL;
    }

    SokBytecodeConstant *constants = (SokBytecodeConstant *)target->constants;
    for (size_t i = 0U; i < source->constant_count; i++)
        if (constants[i].type == SOK_BC_STRING)
            constants[i].as.string.bytes = NULL;
    for (size_t i = 0U; i < source->constant_count; i++) {
        if (source->constants[i].type == SOK_BC_STRING) {
            size_t length = source->constants[i].as.string.length;
            char *bytes;
            if (length == SIZE_MAX) { image_destroy(image); return NULL; }
            bytes = (char *)malloc(length + 1U);
            if (bytes == NULL) { image_destroy(image); return NULL; }
            if (length != 0U)
                memcpy(bytes, source->constants[i].as.string.bytes, length);
            bytes[length] = '\0';
            constants[i].as.string.bytes = bytes;
        }
    }

    SokBytecodePrototype *prototypes =
        (SokBytecodePrototype *)target->prototypes;
    for (size_t i = 0U; i < source->prototype_count; i++)
        prototypes[i].parameter_constants = NULL;
    for (size_t i = 0U; i < source->prototype_count; i++) {
        size_t count = source->prototypes[i].parameter_count;
        uint32_t *parameters = (uint32_t *)image_array_copy(
            source->prototypes[i].parameter_constants, count, sizeof(uint32_t));
        if (count != 0U && parameters == NULL) {
            image_destroy(image);
            return NULL;
        }
        prototypes[i].parameter_constants = parameters;
    }

    SokBytecodeSourceLocation *locations =
        (SokBytecodeSourceLocation *)target->source_map;
    for (size_t i = 0U; i < source->source_map_count; i++)
        locations[i].source_line = NULL;
    for (size_t i = 0U; i < source->source_map_count; i++) {
        size_t length = source->source_map[i].source_line_length;
        if (source->source_map[i].source_line != NULL) {
            char *line;
            if (length == SIZE_MAX) { image_destroy(image); return NULL; }
            line = (char *)malloc(length + 1U);
            if (line == NULL) { image_destroy(image); return NULL; }
            if (length != 0U)
                memcpy(line, source->source_map[i].source_line, length);
            line[length] = '\0';
            locations[i].source_line = line;
        } else {
            locations[i].source_line = NULL;
        }
    }
    return image;
}

SokBytecodeImage *sok_bytecode_image_retain(SokBytecodeImage *image) {
    if (image == NULL || image->references == SIZE_MAX) return NULL;
    image->references++;
    return image;
}

void sok_bytecode_image_release(SokBytecodeImage *image) {
    if (image == NULL || image->references == 0U) return;
    image->references--;
    if (image->references == 0U) image_destroy(image);
}

const SokBytecodeProgram *sok_bytecode_image_program(const SokBytecodeImage *image) {
    return image == NULL ? NULL : &image->program;
}
