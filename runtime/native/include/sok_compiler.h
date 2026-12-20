#ifndef SOK_COMPILER_H
#define SOK_COMPILER_H
#include "sok_parser.h"
#include "sok_bytecode.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
 SOK_COMPILE_OK=0, SOK_COMPILE_INVALID_ARGUMENT, SOK_COMPILE_OUT_OF_MEMORY,
 SOK_COMPILE_UNSUPPORTED_NODE, SOK_COMPILE_INVALID_AST, SOK_COMPILE_LIMIT
} SokCompileCode;
typedef struct SokNativeProgram SokNativeProgram;
typedef struct { SokCompileCode code; size_t node_line, node_column; SokAstKind node_kind; } SokCompileResult;
/* The returned program owns constants, instructions, prototypes and source map. */
SokCompileResult sok_compile_native(const SokAstNode *root, SokNativeProgram **out);
const SokBytecodeProgram *sok_native_program_bytecode(const SokNativeProgram *program);
void sok_native_program_destroy(SokNativeProgram *program);
#ifdef __cplusplus
}
#endif
#endif
