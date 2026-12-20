#ifndef SOK_VM_H
#define SOK_VM_H

#include "sok_bytecode.h"
#include "sok_value.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SOK_VM_DEFAULT_MAX_STACK 65536U

typedef void (*SokVMOutputFn)(void *context, SokValue value);

typedef enum {
    SOK_VM_OK = 0,
    SOK_VM_INVALID_ARGUMENT,
    SOK_VM_INVALID_BYTECODE,
    SOK_VM_OUT_OF_MEMORY,
    SOK_VM_STACK_LIMIT,
    SOK_VM_STACK_UNDERFLOW,
    SOK_VM_TYPE_ERROR,
    SOK_VM_INVALID_OPCODE
} SokVMExecutionCode;

typedef struct {
    SokVMExecutionCode code;
    size_t instruction_offset;
    SokBytecodeValidationCode validation_code;
} SokVMResult;

/* Executes the initial native opcode subset. Runtime ownership stays with caller. */
SokVMResult sok_vm_execute(SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokVMOutputFn output,
                           void *output_context);

#ifdef __cplusplus
}
#endif

#endif
