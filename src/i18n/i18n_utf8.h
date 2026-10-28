#ifndef I18N_I18N_UTF8_H
#define I18N_I18N_UTF8_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"

ENGINE_NODISCARD EngineResult i18n_utf8_decode_next(
    StringView text,
    size_t *inout_byte_offset,
    uint32_t *out_codepoint);

ENGINE_NODISCARD EngineResult i18n_utf8_encode_codepoint(
    uint32_t codepoint,
    char *out_bytes,
    size_t capacity_bytes,
    size_t *out_written_bytes);

ENGINE_NODISCARD EngineResult i18n_utf8_validate(StringView text);

ENGINE_NODISCARD EngineResult i18n_utf8_count_codepoints(
    StringView text,
    size_t *out_codepoint_count);

uint32_t i18n_utf8_codepoint_to_upper(uint32_t codepoint, bool uppercase_dotted_i_mode);

uint32_t i18n_utf8_codepoint_to_lower(uint32_t codepoint, bool uppercase_dotted_i_mode);

ENGINE_NODISCARD EngineResult i18n_utf8_transform_case(
    Allocator *out_allocator,
    StringView text,
    bool convert_to_upper,
    bool uppercase_dotted_i_mode,
    char **out_utf8_bytes,
    size_t *out_length_bytes);

#endif
