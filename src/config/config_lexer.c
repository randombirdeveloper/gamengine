#include "config/config_lexer.h"
#include "config/config_defs.h"
#include "core/core_defs.h"
#include "i18n/i18n_utf8.h"
#include "memory/memory_defs.h"

static bool is_alpha_or_underscore(char ch)
{
    return (ch >= CONFIG_CHAR_LOWER_A && ch <= CONFIG_CHAR_LOWER_Z) ||
           (ch >= CONFIG_CHAR_UPPER_A && ch <= CONFIG_CHAR_UPPER_Z) ||
           ch == CONFIG_CHAR_UNDERSCORE;
}

static bool is_decimal_digit(char ch)
{
    return ch >= CONFIG_CHAR_DIGIT_0 && ch <= CONFIG_CHAR_DIGIT_9;
}

static bool is_ident_continue(char ch)
{
    return is_alpha_or_underscore(ch) || is_decimal_digit(ch) || ch == CONFIG_CHAR_DOT;
}

static void advance_char(ConfigLexer *lexer)
{
    if (lexer->cursor < lexer->source.length_bytes) {
        if (lexer->source.bytes[lexer->cursor] == CONFIG_CHAR_LF) {
            lexer->line_number += U32_ONE;
            lexer->column_number = U32_ONE;
        } else {
            lexer->column_number += U32_ONE;
        }
        lexer->cursor += SIZE_ONE;
    }
}

static size_t consume_digits(ConfigLexer *lexer)
{
    size_t count = SIZE_ZERO;
    while (lexer->cursor < lexer->source.length_bytes && is_decimal_digit(lexer->source.bytes[lexer->cursor])) {
        advance_char(lexer);
        count += SIZE_ONE;
    }
    return count;
}

static EngineResult emit_token(
    ConfigToken *out_tok, ConfigTokenKind kind, StringView lexeme, uint32_t ln, uint32_t col)
{
    out_tok->kind = kind;
    out_tok->lexeme = lexeme;
    out_tok->line_number = ln;
    out_tok->column_number = col;
    return ENGINE_RESULT_OK;
}

static EngineResult lex_identifier_or_bool(ConfigLexer *lexer, uint32_t ln, uint32_t col, ConfigToken *out_tok)
{
    size_t start = lexer->cursor;
    bool prev_was_dot = false;
    StringView view = {0};

    while (lexer->cursor < lexer->source.length_bytes && is_ident_continue(lexer->source.bytes[lexer->cursor])) {
        char ch = lexer->source.bytes[lexer->cursor];
        if (ch == CONFIG_CHAR_DOT && prev_was_dot) {
            return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
        }
        prev_was_dot = (ch == CONFIG_CHAR_DOT);
        advance_char(lexer);
    }
    if (prev_was_dot) {
        return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
    }
    view = string_view_from_parts(lexer->source.bytes + start, lexer->cursor - start);
    if (string_view_equals(view, string_view_from_cstr(CONFIG_LITERAL_TRUE))) {
        out_tok->bool_value = true;
        return emit_token(out_tok, CONFIG_TOKEN_BOOL, view, ln, col);
    }
    if (string_view_equals(view, string_view_from_cstr(CONFIG_LITERAL_FALSE))) {
        out_tok->bool_value = false;
        return emit_token(out_tok, CONFIG_TOKEN_BOOL, view, ln, col);
    }
    return emit_token(out_tok, CONFIG_TOKEN_IDENTIFIER, view, ln, col);
}

static EngineResult lex_number(ConfigLexer *lexer, uint32_t ln, uint32_t col, ConfigToken *out_tok)
{
    size_t start = lexer->cursor;
    bool is_float = false;

    if (lexer->source.bytes[lexer->cursor] == CONFIG_CHAR_PLUS ||
        lexer->source.bytes[lexer->cursor] == CONFIG_CHAR_MINUS) {
        advance_char(lexer);
    }
    if (consume_digits(lexer) == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
    }
    if (lexer->cursor < lexer->source.length_bytes && lexer->source.bytes[lexer->cursor] == CONFIG_CHAR_DOT) {
        is_float = true;
        advance_char(lexer);
        if (consume_digits(lexer) == SIZE_ZERO) {
            return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
        }
    }
    if (lexer->cursor < lexer->source.length_bytes &&
        (lexer->source.bytes[lexer->cursor] == CONFIG_CHAR_LOWER_E ||
         lexer->source.bytes[lexer->cursor] == CONFIG_CHAR_UPPER_E)) {
        is_float = true;
        advance_char(lexer);
        if (lexer->cursor < lexer->source.length_bytes &&
            (lexer->source.bytes[lexer->cursor] == CONFIG_CHAR_PLUS ||
             lexer->source.bytes[lexer->cursor] == CONFIG_CHAR_MINUS)) {
            advance_char(lexer);
        }
        if (consume_digits(lexer) == SIZE_ZERO) {
            return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
        }
    }
    if (lexer->cursor < lexer->source.length_bytes && is_ident_continue(lexer->source.bytes[lexer->cursor])) {
        return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
    }
    return emit_token(
        out_tok,
        is_float ? CONFIG_TOKEN_FLOAT : CONFIG_TOKEN_INTEGER,
        string_view_from_parts(lexer->source.bytes + start, lexer->cursor - start),
        ln, col);
}

static bool map_escape_char(char esc, char *out_mapped)
{
    if (esc == CONFIG_CHAR_QUOTE || esc == CONFIG_CHAR_BACKSLASH) {
        *out_mapped = esc;
        return true;
    }
    if (esc == CONFIG_CHAR_ESC_N) {
        *out_mapped = CONFIG_CHAR_LF;
        return true;
    }
    if (esc == CONFIG_CHAR_ESC_R) {
        *out_mapped = CONFIG_CHAR_CR;
        return true;
    }
    if (esc == CONFIG_CHAR_ESC_T) {
        *out_mapped = CONFIG_CHAR_TAB;
        return true;
    }
    return false;
}

static EngineResult lex_quoted_string(ConfigLexer *lexer, uint32_t ln, uint32_t col, ConfigToken *out_tok)
{
    size_t inner_start = SIZE_ZERO;
    advance_char(lexer);
    inner_start = lexer->cursor;

    while (lexer->cursor < lexer->source.length_bytes) {
        char ch = lexer->source.bytes[lexer->cursor];
        if (ch == CONFIG_CHAR_QUOTE) {
            size_t inner_len = lexer->cursor - inner_start;
            advance_char(lexer);
            return emit_token(
                out_tok, CONFIG_TOKEN_STRING,
                string_view_from_parts(lexer->source.bytes + inner_start, inner_len), ln, col);
        }
        if (ch == CONFIG_CHAR_LF || ch == CONFIG_CHAR_CR || ch == CHAR_NULL_TERMINATOR) {
            return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
        }
        if (ch == CONFIG_CHAR_BACKSLASH) {
            char mapped = CHAR_NULL_TERMINATOR;
            advance_char(lexer);
            if (lexer->cursor >= lexer->source.length_bytes ||
                !map_escape_char(lexer->source.bytes[lexer->cursor], &mapped)) {
                return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
            }
        }
        advance_char(lexer);
    }
    return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
}

EngineResult config_lexer_init(ConfigLexer *out_lexer, StringView utf8_source)
{
    EngineResult utf8_status = ENGINE_RESULT_OK;
    if (out_lexer == NULL || (utf8_source.bytes == NULL && utf8_source.length_bytes > SIZE_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_lexer = (ConfigLexer)CORE_ZERO_INIT;
    utf8_status = i18n_utf8_validate(utf8_source);
    if (utf8_status != ENGINE_RESULT_OK) {
        return utf8_status;
    }
    out_lexer->source = utf8_source;
    out_lexer->line_number = U32_ONE;
    out_lexer->column_number = U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult config_lexer_next_token(ConfigLexer *lexer, ConfigToken *out_token)
{
    uint32_t ln = U32_ZERO;
    uint32_t col = U32_ZERO;
    char ch = CHAR_NULL_TERMINATOR;

    if (lexer == NULL || out_token == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_token = (ConfigToken)CORE_ZERO_INIT;

    while (lexer->cursor < lexer->source.length_bytes) {
        char ws = lexer->source.bytes[lexer->cursor];
        if (ws != CONFIG_CHAR_SPACE && ws != CONFIG_CHAR_TAB && ws != CONFIG_CHAR_CR) {
            break;
        }
        advance_char(lexer);
    }
    ln = lexer->line_number;
    col = lexer->column_number;
    if (lexer->cursor >= lexer->source.length_bytes) {
        return emit_token(out_token, CONFIG_TOKEN_EOF, string_view_empty(), ln, col);
    }
    ch = lexer->source.bytes[lexer->cursor];
    if (ch == CONFIG_CHAR_LF) {
        size_t s = lexer->cursor;
        advance_char(lexer);
        return emit_token(out_token, CONFIG_TOKEN_NEWLINE, string_view_from_parts(lexer->source.bytes + s, SIZE_ONE), ln, col);
    }
    if (ch == CONFIG_CHAR_LBRACKET || ch == CONFIG_CHAR_RBRACKET || ch == CONFIG_CHAR_LPAREN ||
        ch == CONFIG_CHAR_RPAREN || ch == CONFIG_CHAR_EQUALS || ch == CONFIG_CHAR_COMMA) {
        size_t s = lexer->cursor;
        ConfigTokenKind k = (ch == CONFIG_CHAR_LBRACKET) ? CONFIG_TOKEN_LBRACKET :
                            (ch == CONFIG_CHAR_RBRACKET) ? CONFIG_TOKEN_RBRACKET :
                            (ch == CONFIG_CHAR_LPAREN)   ? CONFIG_TOKEN_LPAREN :
                            (ch == CONFIG_CHAR_RPAREN)   ? CONFIG_TOKEN_RPAREN :
                            (ch == CONFIG_CHAR_EQUALS)   ? CONFIG_TOKEN_EQUALS : CONFIG_TOKEN_COMMA;
        advance_char(lexer);
        return emit_token(out_token, k, string_view_from_parts(lexer->source.bytes + s, SIZE_ONE), ln, col);
    }
    if (ch == CONFIG_CHAR_QUOTE) {
        return lex_quoted_string(lexer, ln, col, out_token);
    }
    if (is_alpha_or_underscore(ch)) {
        return lex_identifier_or_bool(lexer, ln, col, out_token);
    }
    if (is_decimal_digit(ch) || ch == CONFIG_CHAR_PLUS || ch == CONFIG_CHAR_MINUS) {
        return lex_number(lexer, ln, col, out_token);
    }
    return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
}

EngineResult config_lexer_unescape_string(
    Allocator *out_allocator, StringView inner_lexeme, char **out_bytes, size_t *out_length_bytes)
{
    size_t idx = INDEX_FIRST;
    size_t out_len = SIZE_ZERO;
    char *buf = NULL;
    size_t write_pos = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (out_bytes != NULL) {
        *out_bytes = NULL;
    }
    if (out_length_bytes != NULL) {
        *out_length_bytes = SIZE_ZERO;
    }
    if (out_allocator == NULL || out_bytes == NULL || out_length_bytes == NULL ||
        (inner_lexeme.bytes == NULL && inner_lexeme.length_bytes > SIZE_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (idx = INDEX_FIRST; idx < inner_lexeme.length_bytes; idx += INDEX_STEP) {
        if (inner_lexeme.bytes[idx] == CONFIG_CHAR_BACKSLASH) {
            char mapped = CHAR_NULL_TERMINATOR;
            idx += SIZE_ONE;
            if (idx >= inner_lexeme.length_bytes || !map_escape_char(inner_lexeme.bytes[idx], &mapped)) {
                return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
            }
        }
        out_len += SIZE_ONE;
    }
    if (out_len == SIZE_ZERO) {
        return ENGINE_RESULT_OK;
    }
    status = allocator_alloc(out_allocator, out_len, MEMORY_MIN_ALIGNMENT_BYTES, (void **)&buf);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    for (idx = INDEX_FIRST; idx < inner_lexeme.length_bytes; idx += INDEX_STEP) {
        char ch = inner_lexeme.bytes[idx];
        if (ch == CONFIG_CHAR_BACKSLASH) {
            idx += SIZE_ONE;
            (void)map_escape_char(inner_lexeme.bytes[idx], &ch);
        }
        buf[write_pos] = ch;
        write_pos += SIZE_ONE;
    }
    *out_bytes = buf;
    *out_length_bytes = out_len;
    return ENGINE_RESULT_OK;
}
