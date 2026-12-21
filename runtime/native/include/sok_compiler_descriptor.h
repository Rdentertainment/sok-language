#ifndef SOK_COMPILER_DESCRIPTOR_H
#define SOK_COMPILER_DESCRIPTOR_H

#include "sok_vm.h"

/* Convert the SOK compiler driver's native_code dictionary into an owned
 * bytecode program. Destroy successful results with the matching function. */
bool sok_compiler_descriptor_to_bytecode(SokRuntime *runtime,
                                         SokValue descriptor,
                                         SokBytecodeProgram *program);
void sok_compiler_descriptor_destroy(SokBytecodeProgram *program);

#endif
