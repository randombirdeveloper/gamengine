#ifndef VFS_VFS_ARCHIVE_FORMAT_H
#define VFS_VFS_ARCHIVE_FORMAT_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"
#include "vfs/vfs_defs.h"

typedef struct VfsArchiveHeaderDisk {
    uint32_t magic_u32;
    uint32_t version_u32;
    uint32_t entry_count;
    uint32_t directory_crc32;
} VfsArchiveHeaderDisk;

typedef struct VfsArchiveEntryDisk {
    char path_utf8[VFS_ARCHIVE_PATH_FIELD_BYTES];
    uint32_t path_length;
    uint32_t payload_crc32;
    uint64_t payload_offset_bytes;
    uint64_t payload_size_bytes;
    uint64_t modified_timestamp_ticks;
} VfsArchiveEntryDisk;

typedef struct VfsArchiveBuildEntry {
    StringView relative_path;
    ByteSpan content;
    uint64_t modified_timestamp_ticks;
} VfsArchiveBuildEntry;

ENGINE_NODISCARD EngineResult vfs_archive_pack_to_buffer(
    Allocator *out_allocator,
    const VfsArchiveBuildEntry *entries,
    size_t entry_count,
    uint8_t **out_blob_bytes,
    size_t *out_blob_size_bytes);

ENGINE_NODISCARD EngineResult vfs_archive_validate_header(
    ByteSpan archive_blob,
    VfsArchiveHeaderDisk *out_header,
    size_t *out_directory_bytes);

#endif
