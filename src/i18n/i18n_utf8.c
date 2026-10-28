#include "i18n/i18n_utf8.h"
#include "core/core_defs.h"
#include "i18n/i18n_defs.h"
#include "memory/memory_defs.h"

static bool is_continuation_byte(uint8_t byte_val)
{
    return (byte_val & I18N_UTF8_CONT_MASK) == I18N_UTF8_CONT_TAG;
}

EngineResult i18n_utf8_decode_next(
    StringView text,
    size_t *inout_byte_offset,
    uint32_t *out_codepoint)
{
    size_t pos = SIZE_ZERO;
    size_t rem = SIZE_ZERO;
    uint8_t b0 = BYTE_ZERO;

    if (inout_byte_offset == NULL || out_codepoint == NULL ||
        (text.bytes == NULL && text.length_bytes > SIZE_ZERO) ||
        *inout_byte_offset >= text.length_bytes) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    pos = *inout_byte_offset;
    rem = text.length_bytes - pos;
    b0 = (uint8_t)text.bytes[pos];

    if (b0 <= I18N_UTF8_ASCII_MAX_BYTE) {
        *out_codepoint = (uint32_t)b0;
        *inout_byte_offset = pos + I18N_UTF8_LEN_1;
        return ENGINE_RESULT_OK;
    }

    if (b0 >= I18N_UTF8_LEAD2_MIN && b0 <= I18N_UTF8_LEAD2_MAX) {
        uint8_t b1 = BYTE_ZERO;
        if (rem < I18N_UTF8_LEN_2) {
            return ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED;
        }
        b1 = (uint8_t)text.bytes[pos + INDEX_SECOND];
        if (!is_continuation_byte(b1)) {
            return ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED;
        }
        *out_codepoint = (((uint32_t)(b0 & I18N_UTF8_LEAD2_PAYLOAD_MASK)) << I18N_UTF8_SHIFT_6) |
                         ((uint32_t)(b1 & I18N_UTF8_CONT_PAYLOAD_MASK));
        *inout_byte_offset = pos + I18N_UTF8_LEN_2;
        return ENGINE_RESULT_OK;
    }

    if (b0 >= I18N_UTF8_LEAD3_MIN && b0 <= I18N_UTF8_LEAD3_MAX) {
        uint8_t b1 = BYTE_ZERO;
        uint8_t b2 = BYTE_ZERO;
        if (rem < I18N_UTF8_LEN_3) {
            return ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED;
        }
        b1 = (uint8_t)text.bytes[pos + I18N_UTF8_LEN_1];
        b2 = (uint8_t)text.bytes[pos + I18N_UTF8_LEN_2];
        if (!is_continuation_byte(b1) || !is_continuation_byte(b2) ||
            (b0 == I18N_UTF8_LEAD3_OVERLONG_BYTE && b1 < I18N_UTF8_LEAD3_OVERLONG_MIN_B1) ||
            (b0 == I18N_UTF8_LEAD3_SURROGATE_BYTE && b1 >= I18N_UTF8_LEAD3_SURROGATE_MIN_B1)) {
            return ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED;
        }
        *out_codepoint = (((uint32_t)(b0 & I18N_UTF8_LEAD3_PAYLOAD_MASK)) << I18N_UTF8_SHIFT_12) |
                         (((uint32_t)(b1 & I18N_UTF8_CONT_PAYLOAD_MASK)) << I18N_UTF8_SHIFT_6) |
                         ((uint32_t)(b2 & I18N_UTF8_CONT_PAYLOAD_MASK));
        *inout_byte_offset = pos + I18N_UTF8_LEN_3;
        return ENGINE_RESULT_OK;
    }

    if (b0 >= I18N_UTF8_LEAD4_MIN && b0 <= I18N_UTF8_LEAD4_MAX) {
        uint8_t b1 = BYTE_ZERO;
        uint8_t b2 = BYTE_ZERO;
        uint8_t b3 = BYTE_ZERO;
        if (rem < I18N_UTF8_LEN_4) {
            return ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED;
        }
        b1 = (uint8_t)text.bytes[pos + I18N_UTF8_LEN_1];
        b2 = (uint8_t)text.bytes[pos + I18N_UTF8_LEN_2];
        b3 = (uint8_t)text.bytes[pos + I18N_UTF8_LEN_3];
        if (!is_continuation_byte(b1) || !is_continuation_byte(b2) || !is_continuation_byte(b3) ||
            (b0 == I18N_UTF8_LEAD4_OVERLONG_BYTE && b1 < I18N_UTF8_LEAD4_OVERLONG_MIN_B1) ||
            (b0 == I18N_UTF8_LEAD4_MAX && b1 > I18N_UTF8_LEAD4_MAX_B1)) {
            return ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED;
        }
        *out_codepoint = (((uint32_t)(b0 & I18N_UTF8_LEAD4_PAYLOAD_MASK)) << I18N_UTF8_SHIFT_18) |
                         (((uint32_t)(b1 & I18N_UTF8_CONT_PAYLOAD_MASK)) << I18N_UTF8_SHIFT_12) |
                         (((uint32_t)(b2 & I18N_UTF8_CONT_PAYLOAD_MASK)) << I18N_UTF8_SHIFT_6) |
                         ((uint32_t)(b3 & I18N_UTF8_CONT_PAYLOAD_MASK));
        *inout_byte_offset = pos + I18N_UTF8_LEN_4;
        return ENGINE_RESULT_OK;
    }

    return ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED;
}

EngineResult i18n_utf8_encode_codepoint(
    uint32_t codepoint,
    char *out_bytes,
    size_t capacity_bytes,
    size_t *out_written_bytes)
{
    if (out_written_bytes != NULL) {
        *out_written_bytes = SIZE_ZERO;
    }
    if (out_bytes == NULL || out_written_bytes == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (codepoint > I18N_UNICODE_MAX_VALID ||
        (codepoint >= I18N_UNICODE_SURROGATE_MIN && codepoint <= I18N_UNICODE_SURROGATE_MAX)) {
        return ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED;
    }
    if (codepoint <= I18N_UNICODE_MAX_ASCII) {
        if (capacity_bytes < I18N_UTF8_LEN_1) {
            return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
        }
        out_bytes[INDEX_FIRST] = (char)codepoint;
        *out_written_bytes = I18N_UTF8_LEN_1;
        return ENGINE_RESULT_OK;
    }
    if (codepoint <= I18N_UNICODE_MAX_2BYTE) {
        if (capacity_bytes < I18N_UTF8_LEN_2) {
            return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
        }
        out_bytes[INDEX_FIRST] = (char)(I18N_UTF8_ENC2_PREFIX | (uint8_t)(codepoint >> I18N_UTF8_SHIFT_6));
        out_bytes[I18N_UTF8_LEN_1] = (char)(I18N_UTF8_CONT_TAG | (uint8_t)(codepoint & I18N_UTF8_CONT_PAYLOAD_MASK));
        *out_written_bytes = I18N_UTF8_LEN_2;
        return ENGINE_RESULT_OK;
    }
    if (codepoint <= I18N_UNICODE_MAX_3BYTE) {
        if (capacity_bytes < I18N_UTF8_LEN_3) {
            return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
        }
        out_bytes[INDEX_FIRST] = (char)(I18N_UTF8_ENC3_PREFIX | (uint8_t)(codepoint >> I18N_UTF8_SHIFT_12));
        out_bytes[I18N_UTF8_LEN_1] = (char)(I18N_UTF8_CONT_TAG | (uint8_t)((codepoint >> I18N_UTF8_SHIFT_6) & I18N_UTF8_CONT_PAYLOAD_MASK));
        out_bytes[I18N_UTF8_LEN_2] = (char)(I18N_UTF8_CONT_TAG | (uint8_t)(codepoint & I18N_UTF8_CONT_PAYLOAD_MASK));
        *out_written_bytes = I18N_UTF8_LEN_3;
        return ENGINE_RESULT_OK;
    }
    if (capacity_bytes < I18N_UTF8_LEN_4) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    out_bytes[INDEX_FIRST] = (char)(I18N_UTF8_ENC4_PREFIX | (uint8_t)(codepoint >> I18N_UTF8_SHIFT_18));
    out_bytes[I18N_UTF8_LEN_1] = (char)(I18N_UTF8_CONT_TAG | (uint8_t)((codepoint >> I18N_UTF8_SHIFT_12) & I18N_UTF8_CONT_PAYLOAD_MASK));
    out_bytes[I18N_UTF8_LEN_2] = (char)(I18N_UTF8_CONT_TAG | (uint8_t)((codepoint >> I18N_UTF8_SHIFT_6) & I18N_UTF8_CONT_PAYLOAD_MASK));
    out_bytes[I18N_UTF8_LEN_3] = (char)(I18N_UTF8_CONT_TAG | (uint8_t)(codepoint & I18N_UTF8_CONT_PAYLOAD_MASK));
    *out_written_bytes = I18N_UTF8_LEN_4;
    return ENGINE_RESULT_OK;
}

EngineResult i18n_utf8_count_codepoints(StringView text, size_t *out_codepoint_count)
{
    size_t offset = SIZE_ZERO;
    size_t count = SIZE_ZERO;

    if (out_codepoint_count == NULL || (text.bytes == NULL && text.length_bytes > SIZE_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_codepoint_count = SIZE_ZERO;

    while (offset < text.length_bytes) {
        uint32_t cp = U32_ZERO;
        EngineResult status = i18n_utf8_decode_next(text, &offset, &cp);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
        count += SIZE_ONE;
    }
    *out_codepoint_count = count;
    return ENGINE_RESULT_OK;
}

EngineResult i18n_utf8_validate(StringView text)
{
    size_t ignored_count = SIZE_ZERO;
    return i18n_utf8_count_codepoints(text, &ignored_count);
}

uint32_t i18n_utf8_codepoint_to_upper(uint32_t cp, bool uppercase_dotted_i_mode)
{
    if (uppercase_dotted_i_mode) {
        if (cp == I18N_CP_LOWER_I) {
            return I18N_CP_TURKISH_UPPER_DOTTED_I;
        }
        if (cp == I18N_CP_TURKISH_LOWER_DOTLESS_I) {
            return I18N_CP_UPPER_I;
        }
    }
    if ((cp >= I18N_CP_LOWER_A && cp <= I18N_CP_LOWER_Z) ||
        (cp >= I18N_CP_LATIN1_LOWER_1_MIN && cp <= I18N_CP_LATIN1_LOWER_1_MAX) ||
        (cp >= I18N_CP_LATIN1_LOWER_2_MIN && cp <= I18N_CP_LATIN1_LOWER_2_MAX)) {
        return cp - I18N_CP_ASCII_CASE_DELTA;
    }
    if (cp == I18N_CP_TURKISH_LOWER_G_BREVE) {
        return I18N_CP_TURKISH_UPPER_G_BREVE;
    }
    return (cp == I18N_CP_TURKISH_LOWER_S_CEDILLA) ? I18N_CP_TURKISH_UPPER_S_CEDILLA : cp;
}

uint32_t i18n_utf8_codepoint_to_lower(uint32_t cp, bool uppercase_dotted_i_mode)
{
    if (cp == I18N_CP_TURKISH_UPPER_DOTTED_I) {
        return I18N_CP_LOWER_I;
    }
    if (uppercase_dotted_i_mode && cp == I18N_CP_UPPER_I) {
        return I18N_CP_TURKISH_LOWER_DOTLESS_I;
    }
    if ((cp >= I18N_CP_UPPER_A && cp <= I18N_CP_UPPER_Z) ||
        (cp >= I18N_CP_LATIN1_UPPER_1_MIN && cp <= I18N_CP_LATIN1_UPPER_1_MAX) ||
        (cp >= I18N_CP_LATIN1_UPPER_2_MIN && cp <= I18N_CP_LATIN1_UPPER_2_MAX)) {
        return cp + I18N_CP_ASCII_CASE_DELTA;
    }
    if (cp == I18N_CP_TURKISH_UPPER_G_BREVE) {
        return I18N_CP_TURKISH_LOWER_G_BREVE;
    }
    return (cp == I18N_CP_TURKISH_UPPER_S_CEDILLA) ? I18N_CP_TURKISH_LOWER_S_CEDILLA : cp;
}

static EngineResult run_case_pass(
    StringView text, bool convert_to_upper, bool uppercase_dotted_i_mode,
    char *optional_out_buf, size_t out_buf_cap, size_t *out_total_bytes)
{
    size_t offset = SIZE_ZERO;
    size_t written = SIZE_ZERO;
    char scratch[I18N_UTF8_MAX_SEQ_BYTES] = {0};

    while (offset < text.length_bytes) {
        uint32_t cp = U32_ZERO;
        size_t enc_len = SIZE_ZERO;
        EngineResult status = i18n_utf8_decode_next(text, &offset, &cp);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
        cp = convert_to_upper ? i18n_utf8_codepoint_to_upper(cp, uppercase_dotted_i_mode)
                              : i18n_utf8_codepoint_to_lower(cp, uppercase_dotted_i_mode);
        status = (optional_out_buf != NULL)
                     ? i18n_utf8_encode_codepoint(cp, optional_out_buf + written, out_buf_cap - written, &enc_len)
                     : i18n_utf8_encode_codepoint(cp, scratch, sizeof(scratch), &enc_len);
        if (status == ENGINE_RESULT_OK) {
            status = memory_add_size_checked(written, enc_len, &written);
        }
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }
    *out_total_bytes = written;
    return ENGINE_RESULT_OK;
}

EngineResult i18n_utf8_transform_case(
    Allocator *out_allocator, StringView text, bool convert_to_upper,
    bool uppercase_dotted_i_mode, char **out_utf8_bytes, size_t *out_length_bytes)
{
    size_t total_out_bytes = SIZE_ZERO;
    size_t second_pass_bytes = SIZE_ZERO;
    char *result_buf = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (out_utf8_bytes != NULL) {
        *out_utf8_bytes = NULL;
    }
    if (out_length_bytes != NULL) {
        *out_length_bytes = SIZE_ZERO;
    }
    if (out_allocator == NULL || out_utf8_bytes == NULL || out_length_bytes == NULL ||
        (text.bytes == NULL && text.length_bytes > SIZE_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = run_case_pass(text, convert_to_upper, uppercase_dotted_i_mode, NULL, SIZE_ZERO, &total_out_bytes);
    if (status != ENGINE_RESULT_OK || total_out_bytes == SIZE_ZERO) {
        return status;
    }
    status = allocator_alloc(out_allocator, total_out_bytes, MEMORY_MIN_ALIGNMENT_BYTES, (void **)&result_buf);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = run_case_pass(
        text, convert_to_upper, uppercase_dotted_i_mode, result_buf, total_out_bytes, &second_pass_bytes);
    if (status != ENGINE_RESULT_OK) {
        EngineResult free_st = allocator_free(out_allocator, result_buf, total_out_bytes);
        (void)free_st;
        return status;
    }
    *out_utf8_bytes = result_buf;
    *out_length_bytes = second_pass_bytes;
    return ENGINE_RESULT_OK;
}
