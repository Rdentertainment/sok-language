#ifndef SOK_VM_LOADER_H
#define SOK_VM_LOADER_H

#include "sok_vm.h"

/* Run a precompiled program with a bytecode-only module loader. Imported modules
 * must be .sokbc files located beside the importing module or in stdlib_path. */
int sok_vm_run_bytecode_file(const char *path, const char *stdlib_path,
                             SokVMOutputFn output, void *output_context);

#endif
