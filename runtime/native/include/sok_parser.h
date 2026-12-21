#ifndef SOK_PARSER_H
#define SOK_PARSER_H
#include "sok_lexer.h"
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
 SOK_AST_BLOCK, SOK_AST_IMPORT, SOK_AST_PRINT, SOK_AST_DECLARE, SOK_AST_ASSIGN,
 SOK_AST_INDEX_ASSIGN, SOK_AST_IF, SOK_AST_WHILE, SOK_AST_FOR, SOK_AST_FUNCTION,
 SOK_AST_RETURN, SOK_AST_EXPRESSION, SOK_AST_LITERAL, SOK_AST_VARIABLE,
 SOK_AST_UNARY, SOK_AST_BINARY, SOK_AST_CALL, SOK_AST_INDEX, SOK_AST_LIST, SOK_AST_DICT
} SokAstKind;
typedef enum { SOK_AST_LITERAL_NULL=0, SOK_AST_LITERAL_BOOL, SOK_AST_LITERAL_NUMBER, SOK_AST_LITERAL_STRING } SokAstLiteralKind;
typedef struct SokAstNode {
 SokAstKind kind; SokAstLiteralKind literal_kind; size_t line, column; char *text; double number; bool number_is_float, boolean, mutable_binding;
 struct SokAstNode **children; size_t child_count, child_capacity;
} SokAstNode;
typedef enum { SOK_PARSE_OK=0, SOK_PARSE_INVALID_ARGUMENT, SOK_PARSE_OUT_OF_MEMORY, SOK_PARSE_UNEXPECTED_TOKEN, SOK_PARSE_EXPECTED_TOKEN } SokParseCode;
typedef struct { SokParseCode code; size_t token_index, line, column; SokTokenKind expected, actual; } SokParseResult;
/* AST owns copied identifier/string/operator text. Tokens may be destroyed after parsing. */
SokParseResult sok_parse(const SokTokenArray *tokens, SokAstNode **out);
void sok_ast_destroy(SokAstNode *node);
const char *sok_ast_kind_name(SokAstKind kind);
#ifdef __cplusplus
}
#endif
#endif
