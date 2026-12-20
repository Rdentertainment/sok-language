#include "sok_vm.h"

#include <math.h>
#include <stdlib.h>

typedef struct {
    SokRuntime *runtime;
    SokValue *values;
    size_t count;
    size_t capacity;
    size_t rooted_count;
} SokVMStack;

static SokVMResult vm_result(SokVMExecutionCode code, size_t offset,
                             SokBytecodeValidationCode validation_code) {
    SokVMResult result = { code, offset, validation_code };
    return result;
}

static bool stack_reserve(SokVMStack *stack) {
    if (stack->count < stack->capacity) return true;
    if (stack->capacity >= SOK_VM_DEFAULT_MAX_STACK) return false;
    size_t capacity = stack->capacity == 0U ? 16U : stack->capacity * 2U;
    if (capacity < stack->capacity || capacity > SOK_VM_DEFAULT_MAX_STACK)
        capacity = SOK_VM_DEFAULT_MAX_STACK;
    if (capacity > SIZE_MAX / sizeof(SokValue)) return false;
    SokValue *values = (SokValue *)realloc(stack->values, capacity * sizeof(SokValue));
    if (values == NULL) return false;
    stack->values = values;
    stack->capacity = capacity;
    return true;
}

static bool stack_push(SokVMStack *stack, SokValue value) {
    if (!stack_reserve(stack)) return false;
    if (!sok_root_push(stack->runtime, value)) return false;
    stack->values[stack->count++] = value;
    stack->rooted_count++;
    return true;
}

static bool stack_pop(SokVMStack *stack, SokValue *out) {
    if (stack->count == 0U || out == NULL) return false;
    *out = stack->values[--stack->count];
    if (!sok_root_pop(stack->runtime, 1U)) return false;
    stack->rooted_count--;
    return true;
}

static bool stack_peek(const SokVMStack *stack, SokValue *out) {
    if (stack->count == 0U || out == NULL) return false;
    *out = stack->values[stack->count - 1U];
    return true;
}

static bool value_truthy(SokValue value, bool *out) {
    if (out == NULL) return false;
    switch (value.type) {
    case SOK_VALUE_NULL: *out = false; return true;
    case SOK_VALUE_BOOL: *out = value.as.boolean; return true;
    case SOK_VALUE_NUMBER: *out = value.as.number != 0.0; return true;
    case SOK_VALUE_OBJECT: *out = true; return true;
    default: return false;
    }
}

static bool constant_to_value(SokRuntime *runtime,
                              const SokBytecodeConstant *constant,
                              SokValue *out) {
    if (constant == NULL || out == NULL) return false;
    switch (constant->type) {
    case SOK_BC_NULL: *out = sok_null(); return true;
    case SOK_BC_BOOL: *out = sok_bool(constant->as.boolean); return true;
    case SOK_BC_NUMBER: *out = sok_number(constant->as.number); return true;
    case SOK_BC_STRING:
        *out = sok_string(runtime, constant->as.string.bytes,
                          constant->as.string.length);
        return sok_value_type(*out) == SOK_VALUE_OBJECT;
    default: return false;
    }
}

static bool name_constant(SokRuntime *runtime, const SokBytecodeProgram *program,
                          uint32_t index, SokValue *out) {
    if (index >= program->constant_count ||
        program->constants[index].type != SOK_BC_STRING) return false;
    return constant_to_value(runtime, &program->constants[index], out);
}

SokVMResult sok_vm_execute(SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokVMOutputFn output,
                           void *output_context) {
    SokVMStack stack = { runtime, NULL, 0U, 0U, 0U };
    SokBytecodeValidationResult validation;
    SokVMResult result = vm_result(SOK_VM_OK, 0U, SOK_BC_VALID);
    size_t ip = 0U, root_base = 0U, environment_root = 0U;
    SokValue environment = sok_null();
    size_t vm_root_count = 0U;

    if (runtime == NULL || program == NULL)
        return vm_result(SOK_VM_INVALID_ARGUMENT, 0U, SOK_BC_INVALID_ARGUMENT);

    validation = sok_bytecode_validate(program);
    if (validation.code != SOK_BC_VALID)
        return vm_result(SOK_VM_INVALID_BYTECODE,
                         validation.instruction_offset, validation.code);

    root_base = sok_root_depth(runtime);
    environment = sok_environment_new(runtime, sok_null());
    if (sok_value_type(environment) != SOK_VALUE_OBJECT) {
        result = vm_result(SOK_VM_OUT_OF_MEMORY, 0U, SOK_BC_VALID);
        goto finished;
    }
    if (!sok_root_push(runtime, environment)) {
        result = vm_result(SOK_VM_OUT_OF_MEMORY, 0U, SOK_BC_VALID);
        goto finished;
    }
    vm_root_count++;
    if (!sok_root_push(runtime, environment)) {
        result = vm_result(SOK_VM_OUT_OF_MEMORY, 0U, SOK_BC_VALID);
        goto finished;
    }
    vm_root_count++;
    environment_root = root_base + 1U;

    while (ip < program->instruction_count) {
        size_t offset = ip;
        const SokBytecodeInstruction *instruction = &program->instructions[ip++];
        SokValue value = sok_null();

        switch (instruction->opcode) {
        case SOK_BC_HALT:
            goto finished;
        case SOK_BC_CONST:
            if (!constant_to_value(runtime, &program->constants[instruction->a], &value)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!stack_push(&stack, value)) {
                result = vm_result(stack.count >= SOK_VM_DEFAULT_MAX_STACK
                                   ? SOK_VM_STACK_LIMIT : SOK_VM_OUT_OF_MEMORY,
                                   offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        case SOK_BC_LOAD:
        case SOK_BC_DEFINE:
        case SOK_BC_STORE: {
            SokValue name = sok_null();
            if (!name_constant(runtime, program, instruction->a, &name)) {
                result = vm_result(SOK_VM_INVALID_BYTECODE, offset, SOK_BC_INVALID_CONSTANT);
                goto finished;
            }
            if (instruction->opcode == SOK_BC_LOAD) {
                if (!sok_environment_get(runtime, environment, name, &value)) {
                    result = vm_result(SOK_VM_NAME_ERROR, offset, SOK_BC_VALID);
                    goto finished;
                }
                if (!stack_push(&stack, value)) {
                    result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                    goto finished;
                }
            } else {
                if (!stack_pop(&stack, &value)) {
                    result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                    goto finished;
                }
                if (instruction->opcode == SOK_BC_DEFINE) {
                    if (sok_environment_has_local(runtime, environment, name)) {
                        result = vm_result(SOK_VM_DUPLICATE_BINDING, offset, SOK_BC_VALID);
                        goto finished;
                    }
                    if (!sok_environment_define_binding(runtime, environment, name,
                                                        value, instruction->b != 0U)) {
                        result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                        goto finished;
                    }
                } else if (!sok_environment_assign(runtime, environment, name, value)) {
                    SokValue existing = sok_null();
                    result = vm_result(
                        sok_environment_get(runtime, environment, name, &existing)
                            ? SOK_VM_IMMUTABLE_ASSIGNMENT : SOK_VM_NAME_ERROR,
                        offset, SOK_BC_VALID);
                    goto finished;
                }
            }
            break;
        }
        case SOK_BC_ENTER_SCOPE: {
            SokValue child = sok_environment_new(runtime, environment);
            if (sok_value_type(child) != SOK_VALUE_OBJECT) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            environment = child;
            if (!sok_root_set(runtime, environment_root, environment)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }
        case SOK_BC_EXIT_SCOPE:
            if (!sok_environment_parent(runtime, environment, &value) ||
                sok_value_type(value) == SOK_VALUE_NULL) {
                result = vm_result(SOK_VM_SCOPE_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            environment = value;
            (void)sok_root_set(runtime, environment_root, environment);
            break;
        case SOK_BC_PRINT:
            if (!stack_peek(&stack, &value)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            if (output != NULL) output(output_context, value);
            (void)stack_pop(&stack, &value);
            break;
        case SOK_BC_POP:
            if (!stack_pop(&stack, &value)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        case SOK_BC_DUP:
            if (!stack_peek(&stack, &value)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!stack_push(&stack, value)) {
                result = vm_result(stack.count >= SOK_VM_DEFAULT_MAX_STACK
                                   ? SOK_VM_STACK_LIMIT : SOK_VM_OUT_OF_MEMORY,
                                   offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        case SOK_BC_TO_BOOL:
        case SOK_BC_NOT: {
            bool truthy;
            if (!stack_pop(&stack, &value)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!value_truthy(value, &truthy)) {
                result = vm_result(SOK_VM_TYPE_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!stack_push(&stack, sok_bool(
                    instruction->opcode == SOK_BC_NOT ? !truthy : truthy))) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }
        case SOK_BC_NEG: {
            double number;
            if (!stack_pop(&stack, &value)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!sok_value_as_number(value, &number)) {
                result = vm_result(SOK_VM_TYPE_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!stack_push(&stack, sok_number(-number))) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }
        case SOK_BC_JUMP:
            ip = (size_t)instruction->a;
            break;
        case SOK_BC_JUMP_IF_FALSE:
        case SOK_BC_JUMP_IF_TRUE: {
            bool truthy;
            if (!stack_pop(&stack, &value)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!value_truthy(value, &truthy)) {
                result = vm_result(SOK_VM_TYPE_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            if (truthy == (instruction->opcode == SOK_BC_JUMP_IF_TRUE))
                ip = (size_t)instruction->a;
            break;
        }
        default:
            result = vm_result(SOK_VM_INVALID_OPCODE, offset, SOK_BC_VALID);
            goto finished;
        }
    }

finished:
    if (stack.rooted_count != 0U)
        (void)sok_root_pop(runtime, stack.rooted_count);
    if (vm_root_count != 0U)
        (void)sok_root_pop(runtime, vm_root_count);
    free(stack.values);
    return result;
}
