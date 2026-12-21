#ifndef SOK_VM_LOADER_H
#define SOK_VM_LOADER_H

#include "sok_vm.h"

/* Optional initializer for the root environment. It runs after runtime and
 * environment creation but before the program starts. Values created by the
 * callback must be rooted or stored in the supplied environment. */
typedef bool (*SokVMPrepareEnvironmentFn)(SokRuntime *runtime,
                                          SokValue environment,
                                          void *context);

/* Run a precompiled program with a bytecode-only module loader. Imported modules
 * must be .sokbc files located beside the importing module or in stdlib_path. */
int sok_vm_run_bytecode_file(const char *path, const char *stdlib_path,
                             SokVMOutputFn output);
int sok_vm_run_bytecode_file_with_environment(
    const char *path, const char *stdlib_path, SokVMOutputFn output,
    SokVMPrepareEnvironmentFn prepare, void *prepare_context);

#endif
