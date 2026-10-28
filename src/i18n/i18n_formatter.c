#include "i18n/i18n_formatter.h"
#include <stdbool.h>
#include <string.h>
#include "core/core_defs.h"
#include "i18n/i18n_defs.h"
#include "i18n/i18n_utf8.h"
#include "memory/memory_defs.h"

static bool is_valid_token_char(char ch)
{
    return (ch >= I18N_FMT_CHAR_LOWER_A && ch <= I18N_FMT_CHAR_LOWER_Z) ||
           (ch >= I18N_FMT_CHAR_UPPER_A && ch <= I18N_FMT_CHAR_UPPER_Z) ||
           (ch >= I18N_FMT_CHAR_ZERO && ch <= I18N_FMT_CHAR_DIGIT_9) ||
           ch == I18N_FMT_CHAR_UNDERSCORE;
}

static EngineResult parse_brace_token(
    StringView src,
    size_t open_index,
    StringView *out_token,
    size_t *out_next_index)
{
    size_t cursor = open_index + SIZE_ONE;
    while (cursor < src.length_bytes && src.bytes[cursor] != I18N_FMT_CHAR_CLOSE_BRACE) {
        if (!is_valid_token_char(src.bytes[cursor])) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        cursor += SIZE_ONE;
    }
    if (cursor >= src.length_bytes || cursor == (open_index + SIZE_ONE)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_token = string_view_from_parts(src.bytes + open_index + SIZE_ONE, cursor - (open_index + SIZE_ONE));
    *out_next_index = cursor + SIZE_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult find_param_value(
    StringView token_name,
    const I18nFormatParam *params,
    size_t param_count,
    StringView *out_value)
{
    for (size_t idx = INDEX_FIRST; idx < param_count; idx += INDEX_STEP) {
        if (string_view_equals(params[idx].name, token_name)) {
            *out_value = params[idx].value;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

static EngineResult checked_add_size(size_t base, size_t delta, size_t *out_sum)
{
    if (delta > (SIZE_MAX - base)) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }
    *out_sum = base + delta;
    return ENGINE_RESULT_OK;
}

static EngineResult validate_inputs(
    StringView template_utf8,
    const I18nFormatParam *params,
    size_t param_count)
{
    EngineResult st = i18n_utf8_validate(template_utf8);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    for (size_t idx = INDEX_FIRST; idx < param_count; idx += INDEX_STEP) {
        if (string_view_is_empty(params[idx].name)) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        st = i18n_utf8_validate(params[idx].value);
        if (st != ENGINE_RESULT_OK) {
            return st;
        }
    }
    return ENGINE_RESULT_OK;
}

static EngineResult run_format_pass(
    StringView tmpl,
    const I18nFormatParam *params,
    size_t param_count,
    char *write_buf,
    size_t *out_total_bytes)
{
    size_t idx = INDEX_FIRST;
    size_t total = SIZE_ZERO;
    while (idx < tmpl.length_bytes) {
        char ch = tmpl.bytes[idx];
        if (ch == I18N_FMT_CHAR_OPEN_BRACE) {
            if ((idx + SIZE_ONE) < tmpl.length_bytes && tmpl.bytes[idx + SIZE_ONE] == I18N_FMT_CHAR_OPEN_BRACE) {
                if (write_buf != NULL) {
                    write_buf[total] = I18N_FMT_CHAR_OPEN_BRACE;
                }
                if (checked_add_size(total, SIZE_ONE, &total) != ENGINE_RESULT_OK) {
                    return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
                }
                idx += I18N_FMT_STEP_ESCAPED_BRACE;
            } else {
                StringView tok = {0};
                StringView val = {0};
                EngineResult st = parse_brace_token(tmpl, idx, &tok, &idx);
                if (st == ENGINE_RESULT_OK) {
                    st = find_param_value(tok, params, param_count, &val);
                }
                if (st != ENGINE_RESULT_OK) {
                    return st;
                }
                if (write_buf != NULL && val.length_bytes > SIZE_ZERO) {
                    memcpy(write_buf + total, val.bytes, val.length_bytes);
                }
                st = checked_add_size(total, val.length_bytes, &total);
                if (st != ENGINE_RESULT_OK) {
                    return st;
                }
            }
        } else if (ch == I18N_FMT_CHAR_CLOSE_BRACE) {
            if ((idx + SIZE_ONE) >= tmpl.length_bytes || tmpl.bytes[idx + SIZE_ONE] != I18N_FMT_CHAR_CLOSE_BRACE) {
                return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
            }
            if (write_buf != NULL) {
                write_buf[total] = I18N_FMT_CHAR_CLOSE_BRACE;
            }
            if (checked_add_size(total, SIZE_ONE, &total) != ENGINE_RESULT_OK) {
                return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
            }
            idx += I18N_FMT_STEP_ESCAPED_BRACE;
        } else {
            if (write_buf != NULL) {
                write_buf[total] = ch;
            }
            if (checked_add_size(total, SIZE_ONE, &total) != ENGINE_RESULT_OK) {
                return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
            }
            idx += SIZE_ONE;
        }
    }
    *out_total_bytes = total;
    return ENGINE_RESULT_OK;
}

EngineResult i18n_formatter_format(
    Allocator *out_allocator,
    StringView template_utf8,
    const I18nFormatParam *params,
    size_t param_count,
    char **out_utf8,
    size_t *out_length_bytes)
{
    size_t required_bytes = SIZE_ZERO;
    size_t written_bytes = SIZE_ZERO;
    char *buf = NULL;
    EngineResult st = ENGINE_RESULT_OK;

    if (out_utf8 != NULL) {
        *out_utf8 = NULL;
    }
    if (out_length_bytes != NULL) {
        *out_length_bytes = SIZE_ZERO;
    }
    if (out_allocator == NULL || out_utf8 == NULL || out_length_bytes == NULL ||
        (template_utf8.bytes == NULL && template_utf8.length_bytes > SIZE_ZERO) ||
        (param_count > SIZE_ZERO && params == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    st = validate_inputs(template_utf8, params, param_count);
    if (st == ENGINE_RESULT_OK) {
        st = run_format_pass(template_utf8, params, param_count, NULL, &required_bytes);
    }
    if (st != ENGINE_RESULT_OK || required_bytes == SIZE_ZERO) {
        return st;
    }
    st = allocator_alloc(out_allocator, required_bytes, MEMORY_MIN_ALIGNMENT_BYTES, (void **)&buf);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = run_format_pass(template_utf8, params, param_count, buf, &written_bytes);
    if (st != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(out_allocator, buf, required_bytes));
        return st;
    }
    *out_utf8 = buf;
    *out_length_bytes = written_bytes;
    return ENGINE_RESULT_OK;
}

EngineResult i18n_formatter_extract_tokens(
    StringView template_utf8,
    StringView *out_tokens,
    size_t max_tokens,
    size_t *out_token_count)
{
    size_t idx = INDEX_FIRST;
    size_t count = SIZE_ZERO;
    EngineResult st = ENGINE_RESULT_OK;

    if (out_token_count != NULL) {
        *out_token_count = SIZE_ZERO;
    }
    if (out_token_count == NULL || (max_tokens > SIZE_ZERO && out_tokens == NULL) ||
        (template_utf8.bytes == NULL && template_utf8.length_bytes > SIZE_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    st = i18n_utf8_validate(template_utf8);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    while (idx < template_utf8.length_bytes) {
        char ch = template_utf8.bytes[idx];
        if (ch == I18N_FMT_CHAR_OPEN_BRACE) {
            if ((idx + SIZE_ONE) < template_utf8.length_bytes &&
                template_utf8.bytes[idx + SIZE_ONE] == I18N_FMT_CHAR_OPEN_BRACE) {
                idx += I18N_FMT_STEP_ESCAPED_BRACE;
            } else {
                StringView tok = {0};
                bool already_seen = false;
                st = parse_brace_token(template_utf8, idx, &tok, &idx);
                if (st != ENGINE_RESULT_OK) {
                    return st;
                }
                for (size_t k = INDEX_FIRST; k < count; k += INDEX_STEP) {
                    if (string_view_equals(out_tokens[k], tok)) {
                        already_seen = true;
                        break;
                    }
                }
                if (!already_seen) {
                    if (count >= max_tokens) {
                        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
                    }
                    out_tokens[count] = tok;
                    count += SIZE_ONE;
                }
            }
        } else if (ch == I18N_FMT_CHAR_CLOSE_BRACE) {
            if ((idx + SIZE_ONE) >= template_utf8.length_bytes ||
                template_utf8.bytes[idx + SIZE_ONE] != I18N_FMT_CHAR_CLOSE_BRACE) {
                return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
            }
            idx += I18N_FMT_STEP_ESCAPED_BRACE;
        } else {
            idx += SIZE_ONE;
        }
    }
    *out_token_count = count;
    return ENGINE_RESULT_OK;
}

EngineResult i18n_formatter_verify_token_parity(
    StringView primary_template,
    StringView secondary_template)
{
    StringView tokens_a[I18N_FMT_MAX_TOKENS] = {0};
    StringView tokens_b[I18N_FMT_MAX_TOKENS] = {0};
    size_t count_a = SIZE_ZERO;
    size_t count_b = SIZE_ZERO;
    if (i18n_formatter_extract_tokens(primary_template, tokens_a, I18N_FMT_MAX_TOKENS, &count_a) != ENGINE_RESULT_OK ||
        i18n_formatter_extract_tokens(secondary_template, tokens_b, I18N_FMT_MAX_TOKENS, &count_b) != ENGINE_RESULT_OK ||
        count_a != count_b) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    for (size_t outer_idx = INDEX_FIRST; outer_idx < count_a; outer_idx += INDEX_STEP) {
        bool matched = false;
        for (size_t inner_idx = INDEX_FIRST; inner_idx < count_b; inner_idx += INDEX_STEP) {
            if (string_view_equals(tokens_a[outer_idx], tokens_b[inner_idx])) {
                matched = true;
                break;
            }
        }
        if (!matched) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
    }
    return ENGINE_RESULT_OK;
}
