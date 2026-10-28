#include "config/config_number.h"
#include <stdbool.h>
#include "config/config_defs.h"
#include "core/core_defs.h"

EngineResult config_parse_int64_view(StringView lexeme, int64_t *out_value)
{
    size_t idx = INDEX_FIRST;
    bool is_neg = false;
    uint64_t limit = CONFIG_INT64_POS_LIMIT_U64;
    uint64_t acc = U64_ZERO;

    if (out_value == NULL || string_view_is_empty(lexeme)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (lexeme.bytes[idx] == CONFIG_CHAR_MINUS || lexeme.bytes[idx] == CONFIG_CHAR_PLUS) {
        is_neg = (lexeme.bytes[idx] == CONFIG_CHAR_MINUS);
        idx += SIZE_ONE;
    }
    if (idx >= lexeme.length_bytes) {
        return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
    }
    limit = is_neg ? CONFIG_INT64_NEG_LIMIT_U64 : CONFIG_INT64_POS_LIMIT_U64;
    for (; idx < lexeme.length_bytes; idx += INDEX_STEP) {
        char ch = lexeme.bytes[idx];
        uint64_t digit = U64_ZERO;
        if (ch < CONFIG_CHAR_DIGIT_0 || ch > CONFIG_CHAR_DIGIT_9) {
            return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
        }
        digit = (uint64_t)(ch - CONFIG_CHAR_DIGIT_0);
        if (acc > ((limit - digit) / CONFIG_DECIMAL_BASE_U64)) {
            return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
        }
        acc = (acc * CONFIG_DECIMAL_BASE_U64) + digit;
    }
    *out_value = is_neg ? ((acc == CONFIG_INT64_NEG_LIMIT_U64) ? INT64_MIN : -(int64_t)acc) : (int64_t)acc;
    return ENGINE_RESULT_OK;
}

EngineResult config_parse_float64_view(StringView lexeme, double *out_value)
{
    size_t idx = INDEX_FIRST;
    bool is_neg = false;
    double val = DOUBLE_ZERO;
    size_t digits = SIZE_ZERO;

    if (out_value == NULL || string_view_is_empty(lexeme)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (lexeme.bytes[idx] == CONFIG_CHAR_MINUS || lexeme.bytes[idx] == CONFIG_CHAR_PLUS) {
        is_neg = (lexeme.bytes[idx] == CONFIG_CHAR_MINUS);
        idx += SIZE_ONE;
    }
    while (idx < lexeme.length_bytes && lexeme.bytes[idx] >= CONFIG_CHAR_DIGIT_0 && lexeme.bytes[idx] <= CONFIG_CHAR_DIGIT_9) {
        val = (val * CONFIG_DECIMAL_BASE_F64) + (double)(lexeme.bytes[idx] - CONFIG_CHAR_DIGIT_0);
        idx += SIZE_ONE;
        digits += SIZE_ONE;
    }
    if (digits == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
    }
    if (idx < lexeme.length_bytes && lexeme.bytes[idx] == CONFIG_CHAR_DOT) {
        double frac_scale = CONFIG_FLOAT_ONE_F64 / CONFIG_DECIMAL_BASE_F64;
        size_t frac_digits = SIZE_ZERO;
        idx += SIZE_ONE;
        while (idx < lexeme.length_bytes && lexeme.bytes[idx] >= CONFIG_CHAR_DIGIT_0 && lexeme.bytes[idx] <= CONFIG_CHAR_DIGIT_9) {
            val += (double)(lexeme.bytes[idx] - CONFIG_CHAR_DIGIT_0) * frac_scale;
            frac_scale /= CONFIG_DECIMAL_BASE_F64;
            idx += SIZE_ONE;
            frac_digits += SIZE_ONE;
        }
        if (frac_digits == SIZE_ZERO) {
            return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
        }
    }
    if (idx < lexeme.length_bytes && (lexeme.bytes[idx] == CONFIG_CHAR_LOWER_E || lexeme.bytes[idx] == CONFIG_CHAR_UPPER_E)) {
        bool exp_neg = false;
        uint32_t exp_val = U32_ZERO;
        size_t exp_digits = SIZE_ZERO;
        uint32_t e_idx = U32_ZERO;
        idx += SIZE_ONE;
        if (idx < lexeme.length_bytes && (lexeme.bytes[idx] == CONFIG_CHAR_MINUS || lexeme.bytes[idx] == CONFIG_CHAR_PLUS)) {
            exp_neg = (lexeme.bytes[idx] == CONFIG_CHAR_MINUS);
            idx += SIZE_ONE;
        }
        while (idx < lexeme.length_bytes && lexeme.bytes[idx] >= CONFIG_CHAR_DIGIT_0 && lexeme.bytes[idx] <= CONFIG_CHAR_DIGIT_9) {
            exp_val = (exp_val * (uint32_t)CONFIG_DECIMAL_BASE_U64) + (uint32_t)(lexeme.bytes[idx] - CONFIG_CHAR_DIGIT_0);
            if (exp_val > CONFIG_MAX_EXPONENT_ABS) {
                return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
            }
            idx += SIZE_ONE;
            exp_digits += SIZE_ONE;
        }
        if (exp_digits == SIZE_ZERO) {
            return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
        }
        for (e_idx = U32_ZERO; e_idx < exp_val; e_idx += U32_ONE) {
            val = exp_neg ? (val / CONFIG_DECIMAL_BASE_F64) : (val * CONFIG_DECIMAL_BASE_F64);
        }
    }
    if (idx != lexeme.length_bytes) {
        return ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
    }
    *out_value = is_neg ? (val * CONFIG_FLOAT_NEGATIVE_ONE_F64) : val;
    return ENGINE_RESULT_OK;
}

EngineResult config_format_int64(
    int64_t value,
    char *out_buffer,
    size_t buffer_capacity,
    size_t *out_length)
{
    char rev[CONFIG_MAX_KEY_PATH_BYTES] = {0};
    size_t rev_len = SIZE_ZERO;
    bool is_neg = (value < I64_ZERO);
    uint64_t mag = is_neg ? ((value == INT64_MIN) ? CONFIG_INT64_NEG_LIMIT_U64 : (uint64_t)(-value))
                          : (uint64_t)value;
    size_t total_len = SIZE_ZERO;
    size_t write_pos = SIZE_ZERO;
    size_t idx = INDEX_FIRST;

    if (out_buffer == NULL || out_length == NULL || buffer_capacity <= SIZE_ONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_length = SIZE_ZERO;
    out_buffer[INDEX_FIRST] = CHAR_NULL_TERMINATOR;

    do {
        rev[rev_len] = (char)(CONFIG_CHAR_DIGIT_0 + (char)(mag % CONFIG_DECIMAL_BASE_U64));
        rev_len += SIZE_ONE;
        mag /= CONFIG_DECIMAL_BASE_U64;
    } while (mag > U64_ZERO);

    total_len = rev_len + (is_neg ? SIZE_ONE : SIZE_ZERO);
    if ((total_len + SIZE_ONE) > buffer_capacity) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    if (is_neg) {
        out_buffer[write_pos] = CONFIG_CHAR_MINUS;
        write_pos += SIZE_ONE;
    }
    for (idx = INDEX_FIRST; idx < rev_len; idx += INDEX_STEP) {
        out_buffer[write_pos] = rev[(rev_len - SIZE_ONE) - idx];
        write_pos += SIZE_ONE;
    }
    out_buffer[write_pos] = CHAR_NULL_TERMINATOR;
    *out_length = write_pos;
    return ENGINE_RESULT_OK;
}
