#define _GNU_SOURCE
#include "sok_lexer.h"

#include <assert.h>
#include <locale.h>
#include <stdbool.h>
#include <string.h>

int main(void) {
    const char source[] =
        "tulis \"Halo\\nSOK\" # comment\n"
        "tetep umur = 24\n"
        "mun umur >= 18 { tulis leres } lain { tulis salah }\n"
        "paké modul\n"
        "tulis 'é'";
    SokTokenArray tokens = {0};
    SokLexResult result = sok_lex(source, sizeof(source) - 1U, &tokens);
    assert(result.code == SOK_LEX_OK);
    assert(tokens.count > 20U);
    assert(tokens.items[0].kind == SOK_TOKEN_TULIS);
    assert(tokens.items[1].kind == SOK_TOKEN_STRING);
    assert(tokens.items[1].string_length == 8U);
    assert(memcmp(tokens.items[1].string_value, "Halo\nSOK", 8U) == 0);
    assert(tokens.items[2].kind == SOK_TOKEN_NEWLINE);
    assert(tokens.items[3].kind == SOK_TOKEN_TETEP);
    assert(tokens.items[4].kind == SOK_TOKEN_IDENT);
    assert(tokens.items[5].kind == SOK_TOKEN_EQUAL);
    assert(tokens.items[6].kind == SOK_TOKEN_NUMBER);
    assert(tokens.items[6].number == 24.0);
    bool saw_greater_equal = false, saw_import = false, saw_utf8_string = false;
    for (size_t i = 0U; i < tokens.count; i++) {
        if (tokens.items[i].kind == SOK_TOKEN_GREATER_EQUAL) saw_greater_equal = true;
        if (tokens.items[i].kind == SOK_TOKEN_IMPORT) saw_import = true;
        if (tokens.items[i].kind == SOK_TOKEN_STRING &&
            tokens.items[i].string_length == 2U &&
            memcmp(tokens.items[i].string_value, "é", 2U) == 0)
            saw_utf8_string = true;
    }
    assert(saw_greater_equal && saw_import && saw_utf8_string);
    assert(tokens.items[tokens.count - 1U].kind == SOK_TOKEN_EOF);
    assert(tokens.items[0].line == 1U && tokens.items[0].column == 1U);
    sok_token_array_destroy(&tokens);

    /* Token columns count Unicode code points, not UTF-8 bytes. */
    const char unicode_columns[] = "\"é🙂\" tulis 1";
    result = sok_lex(unicode_columns, sizeof(unicode_columns) - 1U, &tokens);
    assert(result.code == SOK_LEX_OK && tokens.count == 4U);
    assert(tokens.items[0].kind == SOK_TOKEN_STRING &&
           tokens.items[0].line == 1U && tokens.items[0].column == 1U);
    assert(tokens.items[1].kind == SOK_TOKEN_TULIS &&
           tokens.items[1].line == 1U && tokens.items[1].column == 6U);
    assert(tokens.items[2].kind == SOK_TOKEN_NUMBER &&
           tokens.items[2].line == 1U && tokens.items[2].column == 12U);
    assert(tokens.items[3].kind == SOK_TOKEN_EOF &&
           tokens.items[3].line == 1U && tokens.items[3].column == 13U);
    sok_token_array_destroy(&tokens);

    result = sok_lex("\"é🙂\" @", sizeof("\"é🙂\" @") - 1U, &tokens);
    assert(result.code == SOK_LEX_INVALID_CHARACTER);
    assert(result.line == 1U && result.column == 6U);
    assert(tokens.items == NULL && tokens.count == 0U);

    /* CRLF separators and physical newlines inside strings preserve source positions. */
    const char newline_positions[] = "tulis 1\r\ntulis 'a\nb' tulis 2";
    result = sok_lex(newline_positions, sizeof(newline_positions) - 1U, &tokens);
    assert(result.code == SOK_LEX_OK && tokens.count == 8U);
    assert(tokens.items[2].kind == SOK_TOKEN_NEWLINE &&
           tokens.items[2].line == 1U && tokens.items[2].column == 9U);
    assert(tokens.items[3].kind == SOK_TOKEN_TULIS &&
           tokens.items[3].line == 2U && tokens.items[3].column == 1U);
    assert(tokens.items[4].kind == SOK_TOKEN_STRING &&
           tokens.items[4].line == 2U && tokens.items[4].column == 7U);
    assert(tokens.items[4].string_length == 3U &&
           memcmp(tokens.items[4].string_value, "a\nb", 3U) == 0);
    assert(tokens.items[5].kind == SOK_TOKEN_TULIS &&
           tokens.items[5].line == 3U && tokens.items[5].column == 4U);
    assert(tokens.items[6].kind == SOK_TOKEN_NUMBER &&
           tokens.items[6].line == 3U && tokens.items[6].column == 10U);
    assert(tokens.items[7].kind == SOK_TOKEN_EOF &&
           tokens.items[7].line == 3U && tokens.items[7].column == 11U);
    sok_token_array_destroy(&tokens);

    result = sok_lex("\"unterminated", 13U, &tokens);
    assert(result.code == SOK_LEX_UNTERMINATED_STRING);
    assert(tokens.items == NULL && tokens.count == 0U);

    result = sok_lex("@", 1U, &tokens);
    assert(result.code == SOK_LEX_INVALID_CHARACTER);
    assert(tokens.items == NULL && tokens.count == 0U);

    /* Decimal literals outside the finite binary64 range are rejected. */
    char overflow_number[402];
    memset(overflow_number, '9', sizeof(overflow_number) - 1U);
    overflow_number[sizeof(overflow_number) - 1U] = '\0';
    result = sok_lex(overflow_number, strlen(overflow_number), &tokens);
    assert(result.code == SOK_LEX_INVALID_NUMBER);
    assert(tokens.items == NULL && tokens.count == 0U);

    char underflow_number[406] = "0.";
    memset(underflow_number + 2U, '0', sizeof(underflow_number) - 4U);
    underflow_number[sizeof(underflow_number) - 2U] = '1';
    underflow_number[sizeof(underflow_number) - 1U] = '\0';
    result = sok_lex(underflow_number, strlen(underflow_number), &tokens);
    assert(result.code == SOK_LEX_INVALID_NUMBER);
    assert(tokens.items == NULL && tokens.count == 0U);

    result = sok_lex("12.5", 4U, &tokens);
    assert(result.code == SOK_LEX_OK && tokens.count == 2U);
    assert(tokens.items[0].kind == SOK_TOKEN_NUMBER &&
           tokens.items[0].number == 12.5);
    sok_token_array_destroy(&tokens);

    /* When a decimal-comma locale is installed, SOK's dot syntax must still work. */
    locale_t decimal_comma_locale = newlocale(
        LC_NUMERIC_MASK, "de_DE.UTF-8", (locale_t)0);
    if (decimal_comma_locale == (locale_t)0)
        decimal_comma_locale = newlocale(LC_NUMERIC_MASK, "fr_FR.UTF-8", (locale_t)0);
    if (decimal_comma_locale != (locale_t)0) {
        locale_t previous_locale = uselocale(decimal_comma_locale);
        assert(previous_locale != (locale_t)0);
        result = sok_lex("12.5", 4U, &tokens);
        uselocale(previous_locale);
        freelocale(decimal_comma_locale);
        assert(result.code == SOK_LEX_OK && tokens.count == 2U);
        assert(tokens.items[0].kind == SOK_TOKEN_NUMBER &&
               tokens.items[0].number == 12.5);
        sok_token_array_destroy(&tokens);
    }

    result = sok_lex("1 1.0 42.5", 10U, &tokens);
    assert(result.code == SOK_LEX_OK && tokens.count == 4U);
    assert(tokens.items[0].kind == SOK_TOKEN_NUMBER && !tokens.items[0].number_is_float);
    assert(tokens.items[1].kind == SOK_TOKEN_NUMBER && tokens.items[1].number_is_float);
    assert(tokens.items[2].kind == SOK_TOKEN_NUMBER && tokens.items[2].number_is_float);
    sok_token_array_destroy(&tokens);

    result = sok_lex("éclair", strlen("éclair"), &tokens);
    assert(result.code == SOK_LEX_OK && tokens.count == 2U);
    assert(tokens.items[0].kind == SOK_TOKEN_IDENT);
    assert(tokens.items[0].length == strlen("éclair"));
    sok_token_array_destroy(&tokens);

    result = sok_lex("λ", strlen("λ"), &tokens);
    assert(result.code == SOK_LEX_INVALID_CHARACTER);
    assert(tokens.items == NULL && tokens.count == 0U);

    result = sok_lex("١", strlen("١"), &tokens);
    assert(result.code == SOK_LEX_INVALID_CHARACTER);
    assert(tokens.items == NULL && tokens.count == 0U);

    result = sok_lex("²", strlen("²"), &tokens);
    assert(result.code == SOK_LEX_INVALID_CHARACTER);
    assert(tokens.items == NULL && tokens.count == 0U);
    return 0;
}
