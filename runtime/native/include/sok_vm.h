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
    SOK_VM_IMPORT_ERROR,
    SOK_VM_FILE_PATH_ERROR,
    SOK_VM_FILE_NOT_FOUND,
    SOK_VM_FILE_PERMISSION_DENIED,
    SOK_VM_FILE_RESOURCE_LIMIT,
    SOK_VM_FILE_UNSUPPORTED,
    SOK_VM_FILE_IO_ERROR,
    SOK_VM_FILE_ACCESS_UNAVAILABLE
} SokVMExecutionCode;

typedef SokVMExecutionCode (*SokVMFileReadFn)(void *context,
    const char *path, size_t path_length, SokByteBuffer **out);
typedef SokVMExecutionCode (*SokVMFileWriteFn)(void *context,
    const char *path, size_t path_length, const SokByteBuffer *buffer);
typedef struct {
    SokVMFileReadFn read_file;
    SokVMFileWriteFn write_file;
    void *context;
} SokVMFileCapability;

typedef struct {
    SokVMExecutionCode code;
    size_t instruction_offset;
    SokBytecodeValidationCode validation_code;
} SokVMResult;

/* Opaque host authority. Never represent this token as a SOK value. */
typedef struct SokVMTrustedModuleContext SokVMTrustedModuleContext;
SokVMTrustedModuleContext *sok_vm_trusted_module_context_new(void);
void sok_vm_trusted_module_context_destroy(SokVMTrustedModuleContext *context);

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

/* Executes with optional importer and explicit host file capability. A NULL
 * capability disables file I/O builtins. */
SokVMResult sok_vm_execute_in_environment_with_capabilities(
                           SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context,
                           const SokVMFileCapability *file_capability);

/* Executes a runtime-owned opaque PROGRAM. The VM retains the exact
 * immutable image for the duration of execution and roots PROGRAM throughout. */
SokVMResult sok_vm_execute_program_in_environment_with_capabilities(
                           SokRuntime *runtime,
                           SokValue program,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context,
                           const SokVMFileCapability *file_capability);

/* Trusted-module variant for an opaque PROGRAM. The PROGRAM is rooted
 * throughout execution and the exact retained image is registered as trusted. */
SokVMResult sok_vm_execute_program_in_environment_with_trusted_context(
                           SokRuntime *runtime,
                           SokValue program,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context,
                           const SokVMFileCapability *file_capability,
                           SokVMTrustedModuleContext *trusted_context);

/* Host-only trusted-module entry point. Registers this immutable bytecode
 * image in the host context and injects one private probe into this module's
 * local environment. The context must outlive closures created from the image. */
SokVMResult sok_vm_execute_in_environment_with_trusted_context(
                           SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context,
                           const SokVMFileCapability *file_capability,
                           SokVMTrustedModuleContext *trusted_context);

/* Executes ordinary code with the host's registered trusted-image context.
 * This does not inject the private probe; authority is active only while the
 * currently executing bytecode image is the registered trusted VM image. */
SokVMResult sok_vm_execute_in_environment_with_runtime_context(
                           SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context,
                           const SokVMFileCapability *file_capability,
                           SokVMTrustedModuleContext *trusted_context);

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
