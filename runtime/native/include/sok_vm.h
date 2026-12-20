#ifndef SOK_VM_H
#define SOK_VM_H

#include "sok_bytecode.h"
#include "sok_value.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SOK_VM_DEFAULT_MAX_STACK 65536U

typedef void (*SokVMOutputFn)(void *context, SokValue value);
typedef bool (*SokVMImportFn)(void *context, SokRuntime *runtime,
                              const char *module_name, size_t module_name_length,
                              SokValue importing_environment);

typedef enum {
    SOK_VM_OK = 0,
    SOK_VM_INVALID_ARGUMENT,
    SOK_VM_INVALID_BYTECODE,
    SOK_VM_OUT_OF_MEMORY,
    SOK_VM_STACK_LIMIT,
    SOK_VM_STACK_UNDERFLOW,
    SOK_VM_TYPE_ERROR,
    SOK_VM_INVALID_OPCODE,
    SOK_VM_NAME_ERROR,
    SOK_VM_IMMUTABLE_ASSIGNMENT,
    SOK_VM_DUPLICATE_BINDING,
    SOK_VM_SCOPE_ERROR,
    SOK_VM_ARITHMETIC_ERROR,
    SOK_VM_INDEX_ERROR,
    SOK_VM_KEY_ERROR,
    SOK_VM_ARITY_ERROR,
    SOK_VM_RETURN_ERROR,
    SOK_VM_CALL_DEPTH,
    SOK_VM_IMPORT_ERROR
} SokVMExecutionCode;

typedef struct {
    SokVMExecutionCode code;
    size_t instruction_offset;
    SokBytecodeValidationCode validation_code;
} SokVMResult;

/* Executes in an existing lexical environment. The caller retains ownership and
 * must keep the environment rooted for the duration of the call. */
SokVMResult sok_vm_execute_in_environment_with_importer(
                           SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context);

/* Compatibility wrapper; imports fail unless an importer callback is supplied. */
SokVMResult sok_vm_execute_in_environment(SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context);

/* Executes the native opcode subset in a fresh root environment. */
SokVMResult sok_vm_execute(SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokVMOutputFn output,
                           void *output_context);

#ifdef __cplusplus
}
#endif

#endif
