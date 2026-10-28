#include "vfs/vfs_path.h"
#include <stdbool.h>
#include <string.h>
#include "core/core_defs.h"

static bool is_valid_scheme_char(char ch)
{
    return (ch >= VFS_CHAR_LOWER_A && ch <= VFS_CHAR_LOWER_Z) ||
           (ch >= VFS_CHAR_DIGIT_0 && ch <= VFS_CHAR_DIGIT_9) ||
           ch == VFS_CHAR_UNDERSCORE ||
           ch == VFS_CHAR_HYPHEN;
}

static bool is_forbidden_relative_byte(char ch)
{
    uint8_t byte_val = (uint8_t)ch;
    return ch == CHAR_NULL_TERMINATOR ||
           ch == VFS_CHAR_COLON ||
           byte_val < VFS_ASCII_CONTROL_LIMIT ||
           byte_val == VFS_ASCII_DEL_BYTE;
}

static bool is_traversal_segment(StringView segment)
{
    return string_view_equals(segment, string_view_from_cstr(VFS_SEGMENT_DOTDOT));
}

static bool is_self_segment(StringView segment)
{
    return string_view_equals(segment, string_view_from_cstr(VFS_SEGMENT_DOT));
}

EngineResult vfs_path_validate_scheme(StringView scheme)
{
    size_t idx = INDEX_FIRST;

    if (scheme.bytes == NULL || scheme.length_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (scheme.length_bytes >= VFS_MAX_SCHEME_BYTES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    for (idx = INDEX_FIRST; idx < scheme.length_bytes; idx += INDEX_STEP) {
        if (!is_valid_scheme_char(scheme.bytes[idx])) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult vfs_path_normalize_relative(
    StringView raw_relative,
    char *out_buffer,
    size_t buffer_capacity,
    size_t *out_length)
{
    size_t idx = INDEX_FIRST;
    size_t write_pos = SIZE_ZERO;
    size_t seg_start = SIZE_ZERO;

    if (out_buffer == NULL || out_length == NULL || buffer_capacity <= SIZE_ONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_buffer[INDEX_FIRST] = CHAR_NULL_TERMINATOR;
    *out_length = SIZE_ZERO;

    if (raw_relative.bytes == NULL || raw_relative.length_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (raw_relative.bytes[INDEX_FIRST] == VFS_CHAR_SLASH ||
        raw_relative.bytes[INDEX_FIRST] == VFS_CHAR_BACKSLASH) {
        return ENGINE_RESULT_ERR_VFS_PATH_TRAVERSAL_BLOCKED;
    }

    for (idx = INDEX_FIRST; idx < raw_relative.length_bytes; idx += INDEX_STEP) {
        if (is_forbidden_relative_byte(raw_relative.bytes[idx])) {
            return ENGINE_RESULT_ERR_VFS_PATH_TRAVERSAL_BLOCKED;
        }
    }

    seg_start = INDEX_FIRST;
    while (seg_start < raw_relative.length_bytes) {
        size_t seg_end = seg_start;
        StringView segment = {0};

        while (seg_end < raw_relative.length_bytes &&
               raw_relative.bytes[seg_end] != VFS_CHAR_SLASH &&
               raw_relative.bytes[seg_end] != VFS_CHAR_BACKSLASH) {
            seg_end += SIZE_ONE;
        }

        segment = string_view_from_parts(raw_relative.bytes + seg_start, seg_end - seg_start);
        if (segment.length_bytes > SIZE_ZERO) {
            if (is_traversal_segment(segment)) {
                out_buffer[INDEX_FIRST] = CHAR_NULL_TERMINATOR;
                return ENGINE_RESULT_ERR_VFS_PATH_TRAVERSAL_BLOCKED;
            }
            if (!is_self_segment(segment)) {
                size_t sep_extra = (write_pos > SIZE_ZERO) ? SIZE_ONE : SIZE_ZERO;
                if ((write_pos + sep_extra + segment.length_bytes + SIZE_ONE) > buffer_capacity) {
                    out_buffer[INDEX_FIRST] = CHAR_NULL_TERMINATOR;
                    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
                }
                if (write_pos > SIZE_ZERO) {
                    out_buffer[write_pos] = VFS_CHAR_SLASH;
                    write_pos += SIZE_ONE;
                }
                memcpy(out_buffer + write_pos, segment.bytes, segment.length_bytes);
                write_pos += segment.length_bytes;
            }
        }
        seg_start = seg_end + SIZE_ONE;
    }

    if (write_pos == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_buffer[write_pos] = CHAR_NULL_TERMINATOR;
    *out_length = write_pos;
    return ENGINE_RESULT_OK;
}

EngineResult vfs_path_parse_uri(StringView raw_uri, VfsParsedUri *out_parsed)
{
    size_t colon_index = SIZE_ZERO;
    StringView after_at = {0};
    StringView delim_slice = {0};
    StringView scheme_view = {0};
    StringView rel_view = {0};
    EngineResult status = ENGINE_RESULT_OK;

    if (out_parsed == NULL || raw_uri.bytes == NULL || raw_uri.length_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_parsed = (VfsParsedUri)CORE_ZERO_INIT;

    if (raw_uri.bytes[INDEX_FIRST] != VFS_CHAR_AT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = string_view_slice(raw_uri, SIZE_ONE, raw_uri.length_bytes - SIZE_ONE, &after_at);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = string_view_find_byte(after_at, VFS_CHAR_COLON, &colon_index);
    if (status != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = string_view_slice(after_at, colon_index, VFS_SCHEME_DELIMITER_LEN, &delim_slice);
    if (status != ENGINE_RESULT_OK ||
        !string_view_equals(delim_slice, string_view_from_cstr(VFS_SCHEME_DELIMITER))) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    status = string_view_slice(after_at, SIZE_ZERO, colon_index, &scheme_view);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = vfs_path_validate_scheme(scheme_view);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    status = string_view_slice(
        after_at,
        colon_index + VFS_SCHEME_DELIMITER_LEN,
        after_at.length_bytes - (colon_index + VFS_SCHEME_DELIMITER_LEN),
        &rel_view);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    status = vfs_path_normalize_relative(
        rel_view,
        out_parsed->relative_path,
        VFS_MAX_RELATIVE_PATH_BYTES,
        &out_parsed->relative_length);
    if (status != ENGINE_RESULT_OK) {
        *out_parsed = (VfsParsedUri)CORE_ZERO_INIT;
        return status;
    }

    memcpy(out_parsed->scheme, scheme_view.bytes, scheme_view.length_bytes);
    out_parsed->scheme[scheme_view.length_bytes] = CHAR_NULL_TERMINATOR;
    out_parsed->scheme_length = scheme_view.length_bytes;
    return ENGINE_RESULT_OK;
}

StringView vfs_parsed_uri_scheme_view(const VfsParsedUri *parsed)
{
    if (parsed == NULL) {
        return string_view_empty();
    }
    return string_view_from_parts(parsed->scheme, parsed->scheme_length);
}

StringView vfs_parsed_uri_relative_view(const VfsParsedUri *parsed)
{
    if (parsed == NULL) {
        return string_view_empty();
    }
    return string_view_from_parts(parsed->relative_path, parsed->relative_length);
}

EngineResult vfs_path_join_os(
    StringView root_directory,
    StringView normalized_relative,
    char *out_buffer,
    size_t buffer_capacity,
    size_t *out_length)
{
    size_t root_len = SIZE_ZERO;
    size_t total_len = SIZE_ZERO;

    if (out_buffer == NULL || out_length == NULL || buffer_capacity <= SIZE_ONE ||
        root_directory.bytes == NULL || root_directory.length_bytes == SIZE_ZERO ||
        normalized_relative.bytes == NULL || normalized_relative.length_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_length = SIZE_ZERO;
    out_buffer[INDEX_FIRST] = CHAR_NULL_TERMINATOR;

    root_len = root_directory.length_bytes;
    while (root_len > SIZE_ZERO &&
           (root_directory.bytes[root_len - SIZE_ONE] == VFS_CHAR_SLASH ||
            root_directory.bytes[root_len - SIZE_ONE] == VFS_CHAR_BACKSLASH)) {
        root_len -= SIZE_ONE;
    }
    if (root_len == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    total_len = root_len + SIZE_ONE + normalized_relative.length_bytes;
    if ((total_len + SIZE_ONE) > buffer_capacity) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    memcpy(out_buffer, root_directory.bytes, root_len);
    out_buffer[root_len] = VFS_CHAR_SLASH;
    memcpy(out_buffer + root_len + SIZE_ONE, normalized_relative.bytes, normalized_relative.length_bytes);
    out_buffer[total_len] = CHAR_NULL_TERMINATOR;
    *out_length = total_len;
    return ENGINE_RESULT_OK;
}
