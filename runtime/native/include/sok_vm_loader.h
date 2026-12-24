#ifndef SOK_VM_LOADER_H
#define SOK_VM_LOADER_H

#include "sok_vm.h"

/* Optional initializer for the root environment. It runs after runtime and
 * environment creation but before the program starts. Values created by the
 * callback must be rooted or stored in the supplied environment. */
typedef bool (*SokVMPrepareEnvironmentFn)(SokRuntime *runtime,
                                          SokValue environment,
                                          void *context);
typedef bool (*SokVMFinishEnvironmentFn)(SokRuntime *runtime,
                                         SokValue environment,
                                         void *context);

/* Source input used by sok_vm_bind_source_environment. The source bytes remain
 * owned by the caller and need only remain valid during the callback. */
typedef struct {
    const char *source;
    size_t source_length;
} SokVMSourceEnvironment;

/* Bind source_text and source_lines in the root environment. Lines are split
 * on LF; a CR immediately before LF is omitted from the line value. */
bool sok_vm_bind_source_environment(SokRuntime *runtime, SokValue environment,
                                    void *context);

/* Run a precompiled program with a bytecode-only module loader. Imported modules
 * must be .sokbc files located beside the importing module or in stdlib_path. */
int sok_vm_run_bytecode_file(const char *path, const char *stdlib_path,
                             SokVMOutputFn output);
/* Enables root-confined raw-byte file access for the program and its imports. */
int sok_vm_run_bytecode_file_with_io_root(const char *path, const char *stdlib_path,
                                          const char *io_root_path,
                                          SokVMOutputFn output);
int sok_vm_run_bytecode_file_with_callbacks(
    const char *path, const char *stdlib_path, SokVMOutputFn output,
    SokVMPrepareEnvironmentFn prepare, void *prepare_context,
    SokVMFinishEnvironmentFn finish, void *finish_context);
int sok_vm_run_bytecode_file_with_environment(
    const char *path, const char *stdlib_path, SokVMOutputFn output,
    SokVMPrepareEnvironmentFn prepare, void *prepare_context);

#endif
