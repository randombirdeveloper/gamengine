#include "vfs/vfs_archive_format.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/hash_fnv1a.h"
#include "memory/memory_defs.h"
#include "vfs/vfs_path.h"

EngineResult vfs_archive_pack_to_buffer(
    Allocator *out_allocator,
    const VfsArchiveBuildEntry *entries,
    size_t entry_count,
    uint8_t **out_blob_bytes,
    size_t *out_blob_size_bytes)
{
    size_t dir_bytes = SIZE_ZERO;
    size_t header_and_dir = SIZE_ZERO;
    size_t total_bytes = SIZE_ZERO;
    size_t idx = INDEX_FIRST;
    uint8_t *blob = NULL;
    VfsArchiveHeaderDisk hdr = {0};
    size_t payload_cursor = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (out_blob_bytes != NULL) {
        *out_blob_bytes = NULL;
    }
    if (out_blob_size_bytes != NULL) {
        *out_blob_size_bytes = SIZE_ZERO;
    }
    if (out_allocator == NULL || out_blob_bytes == NULL || out_blob_size_bytes == NULL ||
        (entry_count > SIZE_ZERO && entries == NULL) || entry_count > (size_t)VFS_ARCHIVE_MAX_ENTRIES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    status = memory_multiply_size_checked(entry_count, sizeof(VfsArchiveEntryDisk), &dir_bytes);
    if (status == ENGINE_RESULT_OK) {
        status = memory_add_size_checked(sizeof(VfsArchiveHeaderDisk), dir_bytes, &header_and_dir);
    }
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    total_bytes = header_and_dir;
    for (idx = INDEX_FIRST; idx < entry_count; idx += INDEX_STEP) {
        if (entries[idx].content.bytes == NULL && entries[idx].content.length_bytes > SIZE_ZERO) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        status = memory_add_size_checked(total_bytes, entries[idx].content.length_bytes, &total_bytes);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }

    status = allocator_alloc_zeroed(out_allocator, total_bytes, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&blob);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    payload_cursor = header_and_dir;
    for (idx = INDEX_FIRST; idx < entry_count; idx += INDEX_STEP) {
        VfsArchiveEntryDisk disk_ent = {0};
        size_t norm_len = SIZE_ZERO;
        status = vfs_path_normalize_relative(
            entries[idx].relative_path, disk_ent.path_utf8, VFS_ARCHIVE_PATH_FIELD_BYTES, &norm_len);
        if (status != ENGINE_RESULT_OK) {
            EngineResult free_st = allocator_free(out_allocator, blob, total_bytes);
            (void)free_st;
            return status;
        }
        disk_ent.path_length = (uint32_t)norm_len;
        disk_ent.payload_offset_bytes = (uint64_t)payload_cursor;
        disk_ent.payload_size_bytes = (uint64_t)entries[idx].content.length_bytes;
        disk_ent.modified_timestamp_ticks = entries[idx].modified_timestamp_ticks;
        disk_ent.payload_crc32 = hash_fnv1a32_bytes(entries[idx].content.bytes, entries[idx].content.length_bytes);
        if (entries[idx].content.length_bytes > SIZE_ZERO) {
            memcpy(blob + payload_cursor, entries[idx].content.bytes, entries[idx].content.length_bytes);
            payload_cursor += entries[idx].content.length_bytes;
        }
        memcpy(blob + sizeof(VfsArchiveHeaderDisk) + (idx * sizeof(VfsArchiveEntryDisk)), &disk_ent, sizeof(disk_ent));
    }

    hdr.magic_u32 = VFS_ARCHIVE_MAGIC_U32;
    hdr.version_u32 = VFS_ARCHIVE_VERSION_U32;
    hdr.entry_count = (uint32_t)entry_count;
    hdr.directory_crc32 = hash_fnv1a32_bytes(blob + sizeof(VfsArchiveHeaderDisk), dir_bytes);
    memcpy(blob, &hdr, sizeof(hdr));
    *out_blob_bytes = blob;
    *out_blob_size_bytes = total_bytes;
    return ENGINE_RESULT_OK;
}

EngineResult vfs_archive_validate_header(
    ByteSpan archive_blob,
    VfsArchiveHeaderDisk *out_header,
    size_t *out_directory_bytes)
{
    VfsArchiveHeaderDisk hdr = {0};
    size_t dir_bytes = SIZE_ZERO;
    size_t dir_end = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (out_header == NULL || out_directory_bytes == NULL || archive_blob.bytes == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_header = (VfsArchiveHeaderDisk)CORE_ZERO_INIT;
    *out_directory_bytes = SIZE_ZERO;

    if (archive_blob.length_bytes < sizeof(VfsArchiveHeaderDisk)) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    memcpy(&hdr, archive_blob.bytes, sizeof(hdr));
    if (hdr.magic_u32 != VFS_ARCHIVE_MAGIC_U32 || hdr.version_u32 != VFS_ARCHIVE_VERSION_U32 ||
        hdr.entry_count > VFS_ARCHIVE_MAX_ENTRIES) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    status = memory_multiply_size_checked((size_t)hdr.entry_count, sizeof(VfsArchiveEntryDisk), &dir_bytes);
    if (status == ENGINE_RESULT_OK) {
        status = memory_add_size_checked(sizeof(VfsArchiveHeaderDisk), dir_bytes, &dir_end);
    }
    if (status != ENGINE_RESULT_OK || dir_end > archive_blob.length_bytes) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (hash_fnv1a32_bytes(archive_blob.bytes + sizeof(VfsArchiveHeaderDisk), dir_bytes) != hdr.directory_crc32) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    *out_header = hdr;
    *out_directory_bytes = dir_bytes;
    return ENGINE_RESULT_OK;
}
