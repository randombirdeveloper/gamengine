#ifndef VFS_VFS_PATH_H
#define VFS_VFS_PATH_H

#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "vfs/vfs_defs.h"

typedef struct VfsParsedUri {
    char scheme[VFS_MAX_SCHEME_BYTES];
    size_t scheme_length;
    char relative_path[VFS_MAX_RELATIVE_PATH_BYTES];
    size_t relative_length;
} VfsParsedUri;

ENGINE_NODISCARD EngineResult vfs_path_validate_scheme(StringView scheme);

ENGINE_NODISCARD EngineResult vfs_path_normalize_relative(
    StringView raw_relative,
    char *out_buffer,
    size_t buffer_capacity,
    size_t *out_length);

ENGINE_NODISCARD EngineResult vfs_path_parse_uri(
    StringView raw_uri,
    VfsParsedUri *out_parsed);

StringView vfs_parsed_uri_scheme_view(const VfsParsedUri *parsed);

StringView vfs_parsed_uri_relative_view(const VfsParsedUri *parsed);

ENGINE_NODISCARD EngineResult vfs_path_join_os(
    StringView root_directory,
    StringView normalized_relative,
    char *out_buffer,
    size_t buffer_capacity,
    size_t *out_length);

#endif
