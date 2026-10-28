#include "config/config_parser.h"
#include <string.h>
#include "config/config_defs.h"
#include "config/config_lexer.h"
#include "config/config_number.h"
#include "containers/dense_array.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"

static EngineResult parse_value_from_tok(
    ConfigStore *store, ConfigLexer *lexer, ConfigToken first_tok, ConfigValue *out_val);

static EngineResult next_non_newline_token(ConfigLexer *lexer, ConfigToken *out_tok)
{
    EngineResult st = ENGINE_RESULT_OK;
    do {
        st = config_lexer_next_token(lexer, out_tok);
    } while (st == ENGINE_RESULT_OK && out_tok->kind == CONFIG_TOKEN_NEWLINE);
    return st;
}

static bool is_line_terminator(ConfigTokenKind kind)
{
    return kind == CONFIG_TOKEN_NEWLINE || kind == CONFIG_TOKEN_EOF;
}

static EngineResult parse_tuple_value(ConfigLexer *lexer, ConfigValue *out_val)
{
    size_t arity = SIZE_ZERO;
    EngineResult st = ENGINE_RESULT_OK;
    for (;;) {
        ConfigToken tok = {0};
        st = config_lexer_next_token(lexer, &tok);
        if (st != ENGINE_RESULT_OK || (tok.kind != CONFIG_TOKEN_FLOAT && tok.kind != CONFIG_TOKEN_INTEGER) ||
            arity >= CONFIG_MAX_TUPLE_ARITY) {
            return (st != ENGINE_RESULT_OK) ? st : ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
        }
        st = config_parse_float64_view(tok.lexeme, &out_val->tuple_elems[arity]);
        if (st == ENGINE_RESULT_OK) {
            arity += SIZE_ONE;
            st = config_lexer_next_token(lexer, &tok);
        }
        if (st != ENGINE_RESULT_OK || tok.kind == CONFIG_TOKEN_RPAREN) {
            break;
        }
        if (tok.kind != CONFIG_TOKEN_COMMA) {
            return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
        }
    }
    if (st != ENGINE_RESULT_OK || arity < CONFIG_MIN_TUPLE_ARITY) {
        return (st != ENGINE_RESULT_OK) ? st : ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
    }
    out_val->tuple_arity = arity;
    out_val->type = (arity == CONFIG_VEC2_ARITY) ? CONFIG_VALUE_TYPE_VEC2 :
                    ((arity == CONFIG_VEC3_ARITY) ? CONFIG_VALUE_TYPE_VEC3 : CONFIG_VALUE_TYPE_VEC4);
    return ENGINE_RESULT_OK;
}

static EngineResult parse_array_value(ConfigStore *store, ConfigLexer *lexer, ConfigValue *out_val)
{
    DenseArray items = {0};
    DenseArrayConfig cfg = {sizeof(ConfigValue), MEMORY_PTR_ALIGNMENT_BYTES, CONFIG_PARSER_INITIAL_ARRAY_CAP};
    ConfigValueType elem_type = CONFIG_VALUE_TYPE_BOOL;
    ConfigToken tok = {0};
    EngineResult st = dense_array_create(config_store_allocator(store), &cfg, &items);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = next_non_newline_token(lexer, &tok);
    while (st == ENGINE_RESULT_OK && tok.kind != CONFIG_TOKEN_RBRACKET) {
        ConfigValue elem = {0};
        st = parse_value_from_tok(store, lexer, tok, &elem);
        if (st == ENGINE_RESULT_OK &&
            (elem.type == CONFIG_VALUE_TYPE_ARRAY || (dense_array_count(&items) > SIZE_ZERO && elem.type != elem_type))) {
            config_store_release_value(store, &elem);
            st = ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
        }
        if (st != ENGINE_RESULT_OK) {
            break;
        }
        elem_type = elem.type;
        st = dense_array_push_back(&items, &elem, NULL);
        if (st == ENGINE_RESULT_OK) {
            st = next_non_newline_token(lexer, &tok);
        }
        if (st != ENGINE_RESULT_OK || tok.kind == CONFIG_TOKEN_RBRACKET) {
            break;
        }
        st = (tok.kind == CONFIG_TOKEN_COMMA) ? next_non_newline_token(lexer, &tok) : ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
    }
    if (st == ENGINE_RESULT_OK) {
        st = config_store_make_array(
            store, elem_type, (const ConfigValue *)dense_array_raw_data_const(&items), dense_array_count(&items), out_val);
    }
    engine_result_ignore(dense_array_destroy(&items));
    return st;
}

static EngineResult parse_value_from_tok(
    ConfigStore *store, ConfigLexer *lexer, ConfigToken first_tok, ConfigValue *out_val)
{
    *out_val = (ConfigValue)CORE_ZERO_INIT;
    if (first_tok.kind == CONFIG_TOKEN_BOOL) {
        out_val->type = CONFIG_VALUE_TYPE_BOOL;
        out_val->bool_val = first_tok.bool_value;
        return ENGINE_RESULT_OK;
    }
    if (first_tok.kind == CONFIG_TOKEN_INTEGER) {
        out_val->type = CONFIG_VALUE_TYPE_INT64;
        return config_parse_int64_view(first_tok.lexeme, &out_val->int64_val);
    }
    if (first_tok.kind == CONFIG_TOKEN_FLOAT) {
        out_val->type = CONFIG_VALUE_TYPE_FLOAT64;
        return config_parse_float64_view(first_tok.lexeme, &out_val->float64_val);
    }
    if (first_tok.kind == CONFIG_TOKEN_STRING) {
        char *unesc = NULL;
        size_t unesc_len = SIZE_ZERO;
        Allocator *alloc = config_store_allocator(store);
        EngineResult st = config_lexer_unescape_string(alloc, first_tok.lexeme, &unesc, &unesc_len);
        if (st == ENGINE_RESULT_OK) {
            st = config_store_intern_string(store, string_view_from_parts(unesc, unesc_len), &out_val->string_val);
            engine_result_ignore(allocator_free(alloc, unesc, unesc_len));
            out_val->type = CONFIG_VALUE_TYPE_STRING;
        }
        return st;
    }
    if (first_tok.kind == CONFIG_TOKEN_LPAREN) {
        return parse_tuple_value(lexer, out_val);
    }
    return (first_tok.kind == CONFIG_TOKEN_LBRACKET) ? parse_array_value(store, lexer, out_val)
                                                     : ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
}

EngineResult config_parser_parse_value_text(
    ConfigStore *store, StringView value_text, ConfigValue *out_value)
{
    ConfigLexer lexer = {0};
    ConfigToken tok = {0};
    ConfigToken trailing = {0};
    EngineResult st = (store != NULL && out_value != NULL) ? config_lexer_init(&lexer, value_text)
                                                           : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (st == ENGINE_RESULT_OK) {
        st = next_non_newline_token(&lexer, &tok);
    }
    if (st == ENGINE_RESULT_OK) {
        st = parse_value_from_tok(store, &lexer, tok, out_value);
    }
    if (st == ENGINE_RESULT_OK) {
        st = next_non_newline_token(&lexer, &trailing);
        st = (st == ENGINE_RESULT_OK && trailing.kind != CONFIG_TOKEN_EOF) ? ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX : st;
        if (st != ENGINE_RESULT_OK) {
            config_store_release_value(store, out_value);
        }
    }
    return st;
}

static EngineResult parse_section_line(ConfigLexer *lexer, char *sec_buf, size_t cap, size_t *out_sec_len)
{
    ConfigToken sec_tok = {0};
    ConfigToken close_tok = {0};
    ConfigToken end_tok = {0};
    EngineResult st = config_lexer_next_token(lexer, &sec_tok);
    if (st == ENGINE_RESULT_OK) {
        st = config_lexer_next_token(lexer, &close_tok);
    }
    if (st == ENGINE_RESULT_OK) {
        st = config_lexer_next_token(lexer, &end_tok);
    }
    if (st != ENGINE_RESULT_OK || sec_tok.kind != CONFIG_TOKEN_IDENTIFIER ||
        close_tok.kind != CONFIG_TOKEN_RBRACKET || !is_line_terminator(end_tok.kind) ||
        sec_tok.lexeme.length_bytes >= cap) {
        return (st != ENGINE_RESULT_OK) ? st : ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
    }
    memcpy(sec_buf, sec_tok.lexeme.bytes, sec_tok.lexeme.length_bytes);
    *out_sec_len = sec_tok.lexeme.length_bytes;
    return ENGINE_RESULT_OK;
}

static EngineResult parse_assignment_line(
    ConfigStore *store, ConfigLexer *lexer, const char *sec_buf, size_t sec_len, StringView key_lex)
{
    char full_key[CONFIG_MAX_KEY_PATH_BYTES] = {0};
    size_t full_len = sec_len + SIZE_ONE + key_lex.length_bytes;
    ConfigToken eq_tok = {0};
    ConfigToken val_tok = {0};
    ConfigToken end_tok = {0};
    ConfigValue parsed_val = {0};
    EngineResult st = (full_len < sizeof(full_key)) ? config_lexer_next_token(lexer, &eq_tok)
                                                    : ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    if (st == ENGINE_RESULT_OK && eq_tok.kind != CONFIG_TOKEN_EQUALS) {
        st = ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
    }
    if (st == ENGINE_RESULT_OK) {
        memcpy(full_key, sec_buf, sec_len);
        full_key[sec_len] = CONFIG_CHAR_DOT;
        memcpy(full_key + sec_len + SIZE_ONE, key_lex.bytes, key_lex.length_bytes);
        st = config_lexer_next_token(lexer, &val_tok);
    }
    if (st == ENGINE_RESULT_OK) {
        st = parse_value_from_tok(store, lexer, val_tok, &parsed_val);
    }
    if (st == ENGINE_RESULT_OK) {
        st = config_lexer_next_token(lexer, &end_tok);
        st = (st == ENGINE_RESULT_OK && !is_line_terminator(end_tok.kind)) ? ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX : st;
        if (st != ENGINE_RESULT_OK) {
            config_store_release_value(store, &parsed_val);
        }
    }
    return (st == ENGINE_RESULT_OK) ? config_store_set(store, string_view_from_parts(full_key, full_len), parsed_val) : st;
}

EngineResult config_parser_parse_text(ConfigStore *store, StringView utf8_text)
{
    ConfigLexer lexer = {0};
    char section_buf[CONFIG_MAX_KEY_PATH_BYTES] = {0};
    size_t section_len = SIZE_ZERO;
    EngineResult st = (store != NULL) ? config_lexer_init(&lexer, utf8_text) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    while (st == ENGINE_RESULT_OK) {
        ConfigToken tok = {0};
        st = next_non_newline_token(&lexer, &tok);
        if (st != ENGINE_RESULT_OK || tok.kind == CONFIG_TOKEN_EOF) {
            break;
        }
        st = (tok.kind == CONFIG_TOKEN_LBRACKET)
                 ? parse_section_line(&lexer, section_buf, sizeof(section_buf), &section_len)
                 : ((tok.kind == CONFIG_TOKEN_IDENTIFIER && section_len > SIZE_ZERO)
                        ? parse_assignment_line(store, &lexer, section_buf, section_len, tok.lexeme)
                        : ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX);
    }
    return st;
}

EngineResult config_parser_load_vfs(
    ConfigStore *store, const VfsContext *vfs, StringView uri, Allocator *scratch_allocator)
{
    uint8_t *raw_bytes = NULL;
    size_t raw_size = SIZE_ZERO;
    EngineResult st = (store != NULL && vfs != NULL && scratch_allocator != NULL)
                          ? vfs_context_read_entire_file(vfs, uri, scratch_allocator, &raw_bytes, &raw_size)
                          : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = config_parser_parse_text(store, string_view_from_parts((const char *)raw_bytes, raw_size));
    engine_result_ignore(allocator_free(scratch_allocator, raw_bytes, raw_size));
    return st;
}

static EngineResult apply_single_cli_expr(ConfigStore *store, StringView expr)
{
    size_t eq_pos = SIZE_ZERO;
    StringView key_view = {0};
    StringView val_view = {0};
    ConfigValue val = {0};
    EngineResult st = string_view_find_byte(expr, CONFIG_CHAR_EQUALS, &eq_pos);
    if (st == ENGINE_RESULT_OK && eq_pos > SIZE_ZERO) {
        st = string_view_slice(expr, SIZE_ZERO, eq_pos, &key_view);
    } else {
        st = ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
    }
    if (st == ENGINE_RESULT_OK) {
        st = string_view_slice(expr, eq_pos + SIZE_ONE, expr.length_bytes - (eq_pos + SIZE_ONE), &val_view);
    }
    if (st == ENGINE_RESULT_OK) {
        st = config_parser_parse_value_text(store, val_view, &val);
    }
    return (st == ENGINE_RESULT_OK) ? config_store_set(store, string_view_trim_ascii_whitespace(key_view), val) : st;
}

EngineResult config_parser_apply_cli_overrides(
    ConfigStore *store, size_t arg_count, const StringView *args)
{
    StringView set_flag = string_view_from_cstr(CONFIG_CLI_FLAG_SET);
    StringView set_eq = string_view_from_cstr(CONFIG_CLI_FLAG_SET_EQ_PREFIX);
    if (store == NULL || (arg_count > SIZE_ZERO && args == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t idx = INDEX_FIRST; idx < arg_count; idx += INDEX_STEP) {
        StringView expr = {0};
        if (string_view_equals(args[idx], set_flag)) {
            if ((idx + SIZE_ONE) >= arg_count) {
                return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
            }
            expr = args[++idx];
        } else if (string_view_starts_with(args[idx], set_eq)) {
            engine_result_ignore(
                string_view_slice(args[idx], set_eq.length_bytes, args[idx].length_bytes - set_eq.length_bytes, &expr));
        } else {
            continue;
        }
        EngineResult st = apply_single_cli_expr(store, expr);
        if (st != ENGINE_RESULT_OK) {
            return st;
        }
    }
    return ENGINE_RESULT_OK;
}
