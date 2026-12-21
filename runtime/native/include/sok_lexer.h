#ifndef SOK_LEXER_H
#define SOK_LEXER_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SOK_TOKEN_EOF = 0, SOK_TOKEN_NEWLINE, SOK_TOKEN_NUMBER, SOK_TOKEN_STRING,
    SOK_TOKEN_IDENT, SOK_TOKEN_TULIS, SOK_TOKEN_TETEP, SOK_TOKEN_ROBAH,
    SOK_TOKEN_MUN, SOK_TOKEN_LAIN, SOK_TOKEN_SALILA, SOK_TOKEN_KEUR,
    SOK_TOKEN_DINA, SOK_TOKEN_FUNGSI, SOK_TOKEN_IMPORT, SOK_TOKEN_BALIKEUN,
    SOK_TOKEN_TRUE, SOK_TOKEN_FALSE, SOK_TOKEN_NULL, SOK_TOKEN_JEUNG,
    SOK_TOKEN_ATAWA, SOK_TOKEN_TEU, SOK_TOKEN_EQUAL_EQUAL,
    SOK_TOKEN_NOT_EQUAL, SOK_TOKEN_LESS_EQUAL, SOK_TOKEN_GREATER_EQUAL,
    SOK_TOKEN_PLUS, SOK_TOKEN_MINUS, SOK_TOKEN_STAR, SOK_TOKEN_SLASH,
    SOK_TOKEN_PERCENT, SOK_TOKEN_LEFT_PAREN, SOK_TOKEN_RIGHT_PAREN,
    SOK_TOKEN_LEFT_BRACE, SOK_TOKEN_RIGHT_BRACE, SOK_TOKEN_LEFT_BRACKET,
    SOK_TOKEN_RIGHT_BRACKET, SOK_TOKEN_COMMA, SOK_TOKEN_EQUAL,
    SOK_TOKEN_LESS, SOK_TOKEN_GREATER, SOK_TOKEN_BANG, SOK_TOKEN_COLON
} SokTokenKind;

typedef struct {
    SokTokenKind kind;
    const char *lexeme;
    size_t length;
    double number;
    bool number_is_float;
    char *string_value;
    size_t string_length;
    size_t offset;
    size_t line;
    size_t column;
} SokToken;

typedef struct {
    SokToken *items;
    size_t count;
    size_t capacity;
} SokTokenArray;

typedef enum {
    SOK_LEX_OK = 0,
    SOK_LEX_INVALID_ARGUMENT,
    SOK_LEX_OUT_OF_MEMORY,
    SOK_LEX_INVALID_CHARACTER,
    SOK_LEX_UNTERMINATED_STRING,
    SOK_LEX_INVALID_NUMBER
} SokLexCode;

typedef struct {
    SokLexCode code;
    size_t offset;
    size_t line;
    size_t column;
} SokLexResult;

/* Token lexemes borrow source storage; decoded string_value buffers belong to the array. */
SokLexResult sok_lex(const char *source, size_t length, SokTokenArray *out);
void sok_token_array_destroy(SokTokenArray *tokens);
const char *sok_token_kind_name(SokTokenKind kind);

#ifdef __cplusplus
}
#endif

#endif
