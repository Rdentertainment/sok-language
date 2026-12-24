#define _GNU_SOURCE
#include "sok_lexer.h"

#include <stdbool.h>
#include <errno.h>
#include <locale.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *source;
    size_t length, offset, line, column;
    SokTokenArray *out;
} Lexer;

static SokLexResult lex_result(SokLexCode code, size_t offset,
                               size_t line, size_t column) {
    SokLexResult result = { code, offset, line, column };
    return result;
}

static char peek(const Lexer *lexer, size_t ahead) {
    return ahead < lexer->length - lexer->offset
        ? lexer->source[lexer->offset + ahead] : '\0';
}

static char advance(Lexer *lexer) {
    char ch = lexer->source[lexer->offset++];
    if (ch == '\n') { lexer->line++; lexer->column = 1U; }
    else if (((unsigned char)ch & 0xC0U) != 0x80U) lexer->column++;
    return ch;
}

static bool ascii_digit(unsigned char ch) {
    return ch >= (unsigned char)'0' && ch <= (unsigned char)'9';
}

static bool ascii_alpha(unsigned char ch) {
    return (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z') ||
           (ch >= (unsigned char)'a' && ch <= (unsigned char)'z');
}

static size_t identifier_start_width(const Lexer *lexer) {
    unsigned char ch = (unsigned char)peek(lexer, 0U);
    if (ch == (unsigned char)'_' || ascii_alpha(ch)) return 1U;
    if (ch == 0xC3U && (unsigned char)peek(lexer, 1U) == 0xA9U) return 2U;
    return 0U;
}

static size_t identifier_continue_width(const Lexer *lexer) {
    unsigned char ch = (unsigned char)peek(lexer, 0U);
    if (ch == (unsigned char)'_' || ascii_alpha(ch) || ascii_digit(ch)) return 1U;
    if (ch == 0xC3U && (unsigned char)peek(lexer, 1U) == 0xA9U) return 2U;
    return 0U;
}

static SokTokenKind keyword_kind(const char *word, size_t length) {
#define KEYWORD(text, kind) if (length == sizeof(text)-1U && memcmp(word,text,sizeof(text)-1U)==0) return kind
    KEYWORD("tulis", SOK_TOKEN_TULIS);
    KEYWORD("tetep", SOK_TOKEN_TETEP);
    KEYWORD("robah", SOK_TOKEN_ROBAH);
    KEYWORD("mun", SOK_TOKEN_MUN);
    KEYWORD("lain", SOK_TOKEN_LAIN);
    KEYWORD("salila", SOK_TOKEN_SALILA);
    KEYWORD("keur", SOK_TOKEN_KEUR);
    KEYWORD("dina", SOK_TOKEN_DINA);
    KEYWORD("fungsi", SOK_TOKEN_FUNGSI);
    KEYWORD("paké", SOK_TOKEN_IMPORT);
    KEYWORD("balikeun", SOK_TOKEN_BALIKEUN);
    KEYWORD("leres", SOK_TOKEN_TRUE);
    KEYWORD("salah", SOK_TOKEN_FALSE);
    KEYWORD("kosong", SOK_TOKEN_NULL);
    KEYWORD("jeung", SOK_TOKEN_JEUNG);
    KEYWORD("atawa", SOK_TOKEN_ATAWA);
    KEYWORD("teu", SOK_TOKEN_TEU);
#undef KEYWORD
    return SOK_TOKEN_IDENT;
}

static bool push_token(Lexer *lexer, SokToken token) {
    SokTokenArray *out = lexer->out;
    if (out->count == out->capacity) {
        size_t capacity = out->capacity == 0U ? 32U : out->capacity * 2U;
        if (capacity < out->capacity || capacity > SIZE_MAX / sizeof(SokToken))
            return false;
        SokToken *items = (SokToken *)realloc(out->items, capacity * sizeof(SokToken));
        if (items == NULL) return false;
        out->items = items;
        out->capacity = capacity;
    }
    out->items[out->count++] = token;
    return true;
}

static bool push_simple(Lexer *lexer, SokTokenKind kind,
                        size_t start, size_t line, size_t column) {
    SokToken token = {0};
    token.kind = kind;
    token.lexeme = lexer->source + start;
    token.length = lexer->offset - start;
    token.offset = start;
    token.line = line;
    token.column = column;
    return push_token(lexer, token);
}

static SokLexResult fail(Lexer *lexer, SokLexCode code) {
    return lex_result(code, lexer->offset, lexer->line, lexer->column);
}

SokLexResult sok_lex(const char *source, size_t length, SokTokenArray *out) {
    Lexer lexer;
    if (source == NULL || out == NULL)
        return lex_result(SOK_LEX_INVALID_ARGUMENT, 0U, 1U, 1U);
    memset(out, 0, sizeof(*out));
    lexer.source = source; lexer.length = length; lexer.offset = 0U;
    lexer.line = 1U; lexer.column = 1U; lexer.out = out;
    while (lexer.offset < lexer.length) {
        char ch = peek(&lexer, 0U);
        if (ch == ' ' || ch == '\r' || ch == '\t') { advance(&lexer); continue; }
        if (ch == '\n') {
            size_t start = lexer.offset, line = lexer.line, column = lexer.column;
            advance(&lexer);
            if (!push_simple(&lexer, SOK_TOKEN_NEWLINE, start, line, column))
                goto oom;
            continue;
        }
        if (ch == '#') {
            while (lexer.offset < lexer.length && peek(&lexer, 0U) != '\n')
                advance(&lexer);
            continue;
        }
        size_t start = lexer.offset, line = lexer.line, column = lexer.column;
        if (ascii_digit((unsigned char)ch)) {
            while (ascii_digit((unsigned char)peek(&lexer, 0U))) advance(&lexer);
            bool number_is_float = false;
            if (peek(&lexer, 0U) == '.' && ascii_digit((unsigned char)peek(&lexer, 1U))) {
                number_is_float = true;
                advance(&lexer);
                while (ascii_digit((unsigned char)peek(&lexer, 0U))) advance(&lexer);
            }
            size_t n = lexer.offset - start;
            char *copy = (char *)malloc(n + 1U);
            if (copy == NULL) goto oom;
            memcpy(copy, source + start, n); copy[n] = '\0';
            locale_t numeric_locale = newlocale(LC_NUMERIC_MASK, "C", (locale_t)0);
            if (numeric_locale == (locale_t)0) {
                free(copy);
                goto oom;
            }
            char *end = NULL;
            errno = 0;
            double number = strtod_l(copy, &end, numeric_locale);
            int conversion_errno = errno;
            freelocale(numeric_locale);
            if (end == copy || *end != '\0' || conversion_errno == ERANGE) {
                free(copy);
                goto invalid_number;
            }
            free(copy);
            SokToken token = {0};
            token.kind = SOK_TOKEN_NUMBER; token.lexeme = source + start;
            token.length = n; token.number = number;
            token.number_is_float = number_is_float; token.offset = start;
            token.line = line; token.column = column;
            if (!push_token(&lexer, token)) goto oom;
            continue;
        }
        if (identifier_start_width(&lexer) != 0U) {
            size_t first_width = identifier_start_width(&lexer);
            for (size_t i = 0U; i < first_width; i++) advance(&lexer);
            while (lexer.offset < lexer.length) {
                size_t width = identifier_continue_width(&lexer);
                if (width == 0U) break;
                for (size_t i = 0U; i < width; i++) advance(&lexer);
            }
            size_t n = lexer.offset - start;
            SokToken token = {0};
            token.kind = keyword_kind(source + start, n);
            token.lexeme = source + start; token.length = n;
            token.offset = start; token.line = line; token.column = column;
            if (!push_token(&lexer, token)) goto oom;
            continue;
        }
        if (ch == '\'' || ch == '"') {
            char quote = advance(&lexer);
            char *value = NULL;
            size_t used = 0U, capacity = 0U;
            while (lexer.offset < lexer.length && peek(&lexer, 0U) != quote) {
                char current = advance(&lexer);
                if (current == '\\') {
                    if (lexer.offset >= lexer.length) break;
                    char escaped = advance(&lexer);
                    current = escaped == 'n' ? '\n' : escaped == 't' ? '\t' :
                              escaped == 'r' ? '\r' : escaped;
                }
                if (used == capacity) {
                    size_t next = capacity == 0U ? 16U : capacity * 2U;
                    if (next < capacity) { free(value); goto oom; }
                    char *grown = (char *)realloc(value, next);
                    if (grown == NULL) { free(value); goto oom; }
                    value = grown; capacity = next;
                }
                value[used++] = current;
            }
            if (peek(&lexer, 0U) != quote) {
                free(value);
                SokLexResult result = lex_result(SOK_LEX_UNTERMINATED_STRING,
                                                  start, line, column);
                sok_token_array_destroy(out);
                return result;
            }
            advance(&lexer);
            SokToken token = {0};
            token.kind = SOK_TOKEN_STRING; token.lexeme = source + start;
            token.length = lexer.offset - start; token.string_value = value;
            token.string_length = used; token.offset = start;
            token.line = line; token.column = column;
            if (!push_token(&lexer, token)) { free(value); goto oom; }
            continue;
        }
        {
            char two[3] = { ch, peek(&lexer, 1U), '\0' };
            SokTokenKind kind;
            if (strcmp(two, "==") == 0) kind = SOK_TOKEN_EQUAL_EQUAL;
            else if (strcmp(two, "!=") == 0) kind = SOK_TOKEN_NOT_EQUAL;
            else if (strcmp(two, "<=") == 0) kind = SOK_TOKEN_LESS_EQUAL;
            else if (strcmp(two, ">=") == 0) kind = SOK_TOKEN_GREATER_EQUAL;
            else kind = SOK_TOKEN_EOF;
            if (kind != SOK_TOKEN_EOF) {
                advance(&lexer); advance(&lexer);
                if (!push_simple(&lexer, kind, start, line, column)) goto oom;
                continue;
            }
            switch (ch) {
            case '+': kind = SOK_TOKEN_PLUS; break;
            case '-': kind = SOK_TOKEN_MINUS; break;
            case '*': kind = SOK_TOKEN_STAR; break;
            case '/': kind = SOK_TOKEN_SLASH; break;
            case '%': kind = SOK_TOKEN_PERCENT; break;
            case '(': kind = SOK_TOKEN_LEFT_PAREN; break;
            case ')': kind = SOK_TOKEN_RIGHT_PAREN; break;
            case '{': kind = SOK_TOKEN_LEFT_BRACE; break;
            case '}': kind = SOK_TOKEN_RIGHT_BRACE; break;
            case '[': kind = SOK_TOKEN_LEFT_BRACKET; break;
            case ']': kind = SOK_TOKEN_RIGHT_BRACKET; break;
            case ',': kind = SOK_TOKEN_COMMA; break;
            case '=': kind = SOK_TOKEN_EQUAL; break;
            case '<': kind = SOK_TOKEN_LESS; break;
            case '>': kind = SOK_TOKEN_GREATER; break;
            case '!': kind = SOK_TOKEN_BANG; break;
            case ':': kind = SOK_TOKEN_COLON; break;
            default:
                advance(&lexer);
                {
                    SokLexResult result = lex_result(SOK_LEX_INVALID_CHARACTER,
                                                      start, line, column);
                    sok_token_array_destroy(out);
                    return result;
                }
            }
            advance(&lexer);
            if (!push_simple(&lexer, kind, start, line, column)) goto oom;
        }
    }
    {
        SokToken token = {0};
        token.kind = SOK_TOKEN_EOF; token.lexeme = source + length;
        token.offset = length; token.line = lexer.line; token.column = lexer.column;
        if (!push_token(&lexer, token)) goto oom;
    }
    return lex_result(SOK_LEX_OK, length, lexer.line, lexer.column);

invalid_number:
    {
        SokLexResult result = fail(&lexer, SOK_LEX_INVALID_NUMBER);
        sok_token_array_destroy(out);
        return result;
    }
oom:
    {
        SokLexResult result = fail(&lexer, SOK_LEX_OUT_OF_MEMORY);
        sok_token_array_destroy(out);
        return result;
    }
}

void sok_token_array_destroy(SokTokenArray *tokens) {
    if (tokens == NULL) return;
    for (size_t i = 0U; i < tokens->count; i++) free(tokens->items[i].string_value);
    free(tokens->items);
    memset(tokens, 0, sizeof(*tokens));
}

const char *sok_token_kind_name(SokTokenKind kind) {
    static const char *const names[] = {
        "EOF","NEWLINE","NUMBER","STRING","IDENT","TULIS","TETEP","ROBAH",
        "MUN","LAIN","SALILA","KEUR","DINA","FUNGSI","IMPORT","BALIKEUN",
        "TRUE","FALSE","NULL","JEUNG","ATAWA","TEU","==","!=","<=",">=",
        "+","-","*","/","%","(",")","{","}","[","]",",","=","<",">","!",":"
    };
    return (size_t)kind < sizeof(names)/sizeof(names[0]) ? names[kind] : "INVALID";
}
