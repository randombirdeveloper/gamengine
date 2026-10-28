#ifndef CORE_STRING_VIEW_H
#define CORE_STRING_VIEW_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"

typedef struct StringView {
    const char *bytes;
    size_t length_bytes;
} StringView;

typedef struct ByteSpan {
    const uint8_t *bytes;
    size_t length_bytes;
} ByteSpan;

StringView string_view_empty(void);

StringView string_view_from_parts(const char *bytes, size_t length_bytes);

StringView string_view_from_cstr(const char *null_terminated_str);

bool string_view_is_empty(StringView view);

bool string_view_equals(StringView left_view, StringView right_view);

bool string_view_equals_cstr(StringView view, const char *null_terminated_str);

bool string_view_starts_with(StringView view, StringView prefix);

bool string_view_ends_with(StringView view, StringView suffix);

ENGINE_NODISCARD EngineResult string_view_slice(
    StringView view,
    size_t start_offset_bytes,
    size_t slice_length_bytes,
    StringView *out_slice);

StringView string_view_trim_ascii_whitespace(StringView view);

ENGINE_NODISCARD EngineResult string_view_find_byte(
    StringView view,
    char target_byte,
    size_t *out_index);

ByteSpan byte_span_empty(void);

ByteSpan byte_span_from_parts(const uint8_t *bytes, size_t length_bytes);

ByteSpan byte_span_from_string_view(StringView view);

#endif
