#include "core/string_view.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/string_view_defs.h"

static bool is_ascii_whitespace_char(char character)
{
    return character == STRING_VIEW_CHAR_SPACE ||
           character == STRING_VIEW_CHAR_TAB ||
           character == STRING_VIEW_CHAR_CR ||
           character == STRING_VIEW_CHAR_LF;
}

StringView string_view_empty(void)
{
    StringView view = {0};
    view.bytes = NULL;
    view.length_bytes = SIZE_ZERO;
    return view;
}

StringView string_view_from_parts(const char *bytes, size_t length_bytes)
{
    StringView view = {0};
    if (bytes == NULL || length_bytes == SIZE_ZERO) {
        return string_view_empty();
    }
    view.bytes = bytes;
    view.length_bytes = length_bytes;
    return view;
}

StringView string_view_from_cstr(const char *null_terminated_str)
{
    size_t length = SIZE_ZERO;

    if (null_terminated_str == NULL) {
        return string_view_empty();
    }

    while (length < STRING_VIEW_MAX_CSTR_BYTES &&
           null_terminated_str[length] != CHAR_NULL_TERMINATOR) {
        length += SIZE_ONE;
    }

    return string_view_from_parts(null_terminated_str, length);
}

bool string_view_is_empty(StringView view)
{
    return view.bytes == NULL || view.length_bytes == SIZE_ZERO;
}

bool string_view_equals(StringView left_view, StringView right_view)
{
    if (left_view.length_bytes != right_view.length_bytes) {
        return false;
    }
    if (left_view.length_bytes == SIZE_ZERO) {
        return true;
    }
    if (left_view.bytes == NULL || right_view.bytes == NULL) {
        return false;
    }
    if (left_view.bytes == right_view.bytes) {
        return true;
    }
    return memcmp(left_view.bytes, right_view.bytes, left_view.length_bytes) == I32_ZERO;
}

bool string_view_equals_cstr(StringView view, const char *null_terminated_str)
{
    return string_view_equals(view, string_view_from_cstr(null_terminated_str));
}

bool string_view_starts_with(StringView view, StringView prefix)
{
    StringView head_slice = {0};

    if (prefix.length_bytes == SIZE_ZERO) {
        return true;
    }
    if (view.length_bytes < prefix.length_bytes || view.bytes == NULL || prefix.bytes == NULL) {
        return false;
    }
    head_slice = string_view_from_parts(view.bytes, prefix.length_bytes);
    return string_view_equals(head_slice, prefix);
}

bool string_view_ends_with(StringView view, StringView suffix)
{
    StringView tail_slice = {0};
    size_t start_offset = SIZE_ZERO;

    if (suffix.length_bytes == SIZE_ZERO) {
        return true;
    }
    if (view.length_bytes < suffix.length_bytes || view.bytes == NULL || suffix.bytes == NULL) {
        return false;
    }
    start_offset = view.length_bytes - suffix.length_bytes;
    tail_slice = string_view_from_parts(view.bytes + start_offset, suffix.length_bytes);
    return string_view_equals(tail_slice, suffix);
}

EngineResult string_view_slice(
    StringView view,
    size_t start_offset_bytes,
    size_t slice_length_bytes,
    StringView *out_slice)
{
    if (out_slice == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_slice = string_view_empty();

    if (start_offset_bytes > view.length_bytes ||
        slice_length_bytes > (view.length_bytes - start_offset_bytes)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (slice_length_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_OK;
    }
    if (view.bytes == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    *out_slice = string_view_from_parts(view.bytes + start_offset_bytes, slice_length_bytes);
    return ENGINE_RESULT_OK;
}

StringView string_view_trim_ascii_whitespace(StringView view)
{
    size_t start_index = INDEX_FIRST;
    size_t end_index = view.length_bytes;

    if (string_view_is_empty(view)) {
        return string_view_empty();
    }

    while (start_index < end_index && is_ascii_whitespace_char(view.bytes[start_index])) {
        start_index += INDEX_STEP;
    }
    while (end_index > start_index && is_ascii_whitespace_char(view.bytes[end_index - SIZE_ONE])) {
        end_index -= INDEX_STEP;
    }

    return string_view_from_parts(view.bytes + start_index, end_index - start_index);
}

EngineResult string_view_find_byte(
    StringView view,
    char target_byte,
    size_t *out_index)
{
    size_t scan_index = INDEX_FIRST;

    if (out_index == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_index = SIZE_ZERO;

    if (string_view_is_empty(view)) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    for (scan_index = INDEX_FIRST; scan_index < view.length_bytes; scan_index += INDEX_STEP) {
        if (view.bytes[scan_index] == target_byte) {
            *out_index = scan_index;
            return ENGINE_RESULT_OK;
        }
    }

    return ENGINE_RESULT_ERR_NOT_FOUND;
}

ByteSpan byte_span_empty(void)
{
    ByteSpan span = {0};
    span.bytes = NULL;
    span.length_bytes = SIZE_ZERO;
    return span;
}

ByteSpan byte_span_from_parts(const uint8_t *bytes, size_t length_bytes)
{
    ByteSpan span = {0};
    if (bytes == NULL || length_bytes == SIZE_ZERO) {
        return byte_span_empty();
    }
    span.bytes = bytes;
    span.length_bytes = length_bytes;
    return span;
}

ByteSpan byte_span_from_string_view(StringView view)
{
    if (string_view_is_empty(view)) {
        return byte_span_empty();
    }
    return byte_span_from_parts((const uint8_t *)view.bytes, view.length_bytes);
}
