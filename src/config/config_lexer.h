#ifndef CONFIG_CONFIG_LEXER_H
#define CONFIG_CONFIG_LEXER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"

typedef enum ConfigTokenKind {
    CONFIG_TOKEN_EOF = 0,
    CONFIG_TOKEN_NEWLINE = 1,
    CONFIG_TOKEN_LBRACKET = 2,
    CONFIG_TOKEN_RBRACKET = 3,
    CONFIG_TOKEN_LPAREN = 4,
    CONFIG_TOKEN_RPAREN = 5,
    CONFIG_TOKEN_EQUALS = 6,
    CONFIG_TOKEN_COMMA = 7,
    CONFIG_TOKEN_IDENTIFIER = 8,
    CONFIG_TOKEN_BOOL = 9,
    CONFIG_TOKEN_INTEGER = 10,
    CONFIG_TOKEN_FLOAT = 11,
    CONFIG_TOKEN_STRING = 12
} ConfigTokenKind;

typedef struct ConfigToken {
    ConfigTokenKind kind;
    StringView lexeme;
    bool bool_value;
    uint32_t line_number;
    uint32_t column_number;
} ConfigToken;

typedef struct ConfigLexer {
    StringView source;
    size_t cursor;
    uint32_t line_number;
    uint32_t column_number;
} ConfigLexer;

ENGINE_NODISCARD EngineResult config_lexer_init(
    ConfigLexer *out_lexer,
    StringView utf8_source);

ENGINE_NODISCARD EngineResult config_lexer_next_token(
    ConfigLexer *lexer,
    ConfigToken *out_token);

ENGINE_NODISCARD EngineResult config_lexer_unescape_string(
    Allocator *out_allocator,
    StringView inner_lexeme,
    char **out_bytes,
    size_t *out_length_bytes);

#endif
