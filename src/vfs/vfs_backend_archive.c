#include "vfs/vfs_backend_archive.h"
#include <string.h>
#include "containers/hash_table.h"
#include "core/core_defs.h"
#include "core/hash_fnv1a.h"
#include "memory/memory_defs.h"
#include "vfs/vfs_defs.h"
#include "vfs/vfs_path.h"

typedef struct VfsArchiveRuntimeEntry {
    char path_utf8[VFS_ARCHIVE_PATH_FIELD_BYTES];
    size_t path_length;
    size_t payload_offset;
    size_t payload_size;
    uint64_t modified_timestamp_ticks;
    size_t next_chain_index;
} VfsArchiveRuntimeEntry;

struct VfsBackendArchive {
    Allocator *allocator;
    const uint8_t *blob_bytes;
    uint8_t *owned_blob_bytes;
    size_t blob_size_bytes;
    VfsArchiveRuntimeEntry *entries;
    size_t entry_count;
    HashTable hash_to_head_index;
};

static const VfsArchiveRuntimeEntry *find_archive_entry(
    const VfsBackendArchive *archive, StringView rel_path, EngineResult *out_status)
{
    char norm[VFS_MAX_RELATIVE_PATH_BYTES] = {0};
    size_t norm_len = SIZE_ZERO;
    StringView norm_view = {0};
    uint64_t head_val = U64_ZERO;
    size_t cur_idx = VFS_ARCHIVE_NO_CHAIN_INDEX;

    *out_status = vfs_path_normalize_relative(rel_path, norm, sizeof(norm), &norm_len);
    if (*out_status != ENGINE_RESULT_OK) {
        return NULL;
    }
    norm_view = string_view_from_parts(norm, norm_len);
    if (hash_table_find(&archive->hash_to_head_index, hash_fnv1a64_string_view(norm_view), &head_val) != ENGINE_RESULT_OK) {
        *out_status = ENGINE_RESULT_ERR_NOT_FOUND;
        return NULL;
    }
    cur_idx = (size_t)head_val;
    while (cur_idx != VFS_ARCHIVE_NO_CHAIN_INDEX && cur_idx < archive->entry_count) {
        const VfsArchiveRuntimeEntry *ent = &archive->entries[cur_idx];
        if (string_view_equals(string_view_from_parts(ent->path_utf8, ent->path_length), norm_view)) {
            return ent;
        }
        cur_idx = ent->next_chain_index;
    }
    *out_status = ENGINE_RESULT_ERR_NOT_FOUND;
    return NULL;
}

static EngineResult archive_stat_entry(void *backend_state, StringView rel_path, VfsEntryStat *out_stat)
{
    EngineResult status = ENGINE_RESULT_OK;
    const VfsArchiveRuntimeEntry *ent = find_archive_entry((const VfsBackendArchive *)backend_state, rel_path, &status);
    if (ent == NULL) {
        return status;
    }
    out_stat->exists = true;
    out_stat->is_writable = false;
    out_stat->size_bytes = ent->payload_size;
    out_stat->modified_timestamp_ticks = ent->modified_timestamp_ticks;
    return ENGINE_RESULT_OK;
}

static EngineResult archive_read_entire_file(
    void *backend_state, StringView rel_path, Allocator *out_alloc, uint8_t **out_bytes, size_t *out_size)
{
    const VfsBackendArchive *arc = (const VfsBackendArchive *)backend_state;
    EngineResult status = ENGINE_RESULT_OK;
    const VfsArchiveRuntimeEntry *ent = find_archive_entry(arc, rel_path, &status);
    if (ent == NULL) {
        return status;
    }
    return vfs_copy_span_to_allocator(
        out_alloc, byte_span_from_parts(arc->blob_bytes + ent->payload_offset, ent->payload_size), out_bytes, out_size);
}

static EngineResult archive_open_stream(
    void *backend_state, StringView rel_path, Allocator *stream_alloc, VfsReadStream *out_stream)
{
    const VfsBackendArchive *arc = (const VfsBackendArchive *)backend_state;
    EngineResult status = ENGINE_RESULT_OK;
    const VfsArchiveRuntimeEntry *ent = find_archive_entry(arc, rel_path, &status);
    if (ent == NULL) {
        return status;
    }
    return vfs_memory_stream_open(
        stream_alloc,
        byte_span_from_parts(arc->blob_bytes + ent->payload_offset, ent->payload_size),
        false, NULL, NULL, out_stream);
}

static EngineResult archive_destroy_cb(void *backend_state)
{
    return vfs_backend_archive_destroy((VfsBackendArchive *)backend_state);
}

static const VfsBackendVTable k_archive_vtable = {
    archive_stat_entry, archive_read_entire_file, archive_open_stream, NULL, archive_destroy_cb
};

static EngineResult parse_and_index_archive(VfsBackendArchive *arc)
{
    VfsArchiveHeaderDisk hdr = {0};
    size_t dir_bytes = SIZE_ZERO;
    size_t idx = INDEX_FIRST;
    EngineResult status = vfs_archive_validate_header(
        byte_span_from_parts(arc->blob_bytes, arc->blob_size_bytes), &hdr, &dir_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    status = hash_table_create(
        arc->allocator,
        (hdr.entry_count > U32_ZERO) ? (size_t)hdr.entry_count : VFS_ARCHIVE_MIN_HASH_CAPACITY,
        &arc->hash_to_head_index);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (hdr.entry_count > U32_ZERO) {
        status = allocator_alloc_array_zeroed(
            arc->allocator, (size_t)hdr.entry_count, sizeof(VfsArchiveRuntimeEntry),
            MEMORY_PTR_ALIGNMENT_BYTES, (void **)&arc->entries);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
        arc->entry_count = (size_t)hdr.entry_count;
    }

    for (idx = INDEX_FIRST; idx < (size_t)hdr.entry_count; idx += INDEX_STEP) {
        VfsArchiveEntryDisk disk_e = {0};
        VfsArchiveRuntimeEntry *rt_e = &arc->entries[idx];
        size_t p_off = SIZE_ZERO;
        size_t p_sz = SIZE_ZERO;
        size_t p_end = SIZE_ZERO;
        uint64_t h_key = U64_ZERO;
        uint64_t prev_head = U64_ZERO;

        memcpy(&disk_e, arc->blob_bytes + sizeof(VfsArchiveHeaderDisk) + (idx * sizeof(disk_e)), sizeof(disk_e));
        if (disk_e.path_length == U32_ZERO || (size_t)disk_e.path_length >= VFS_ARCHIVE_PATH_FIELD_BYTES) {
            return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
        }
        if (vfs_path_normalize_relative(
                string_view_from_parts(disk_e.path_utf8, (size_t)disk_e.path_length),
                rt_e->path_utf8, VFS_ARCHIVE_PATH_FIELD_BYTES, &rt_e->path_length) != ENGINE_RESULT_OK) {
            return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
        }
        p_off = (size_t)disk_e.payload_offset_bytes;
        p_sz = (size_t)disk_e.payload_size_bytes;
        if (memory_add_size_checked(p_off, p_sz, &p_end) != ENGINE_RESULT_OK || p_end > arc->blob_size_bytes ||
            hash_fnv1a32_bytes(arc->blob_bytes + p_off, p_sz) != disk_e.payload_crc32) {
            return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
        }
        rt_e->payload_offset = p_off;
        rt_e->payload_size = p_sz;
        rt_e->modified_timestamp_ticks = disk_e.modified_timestamp_ticks;
        h_key = hash_fnv1a64_string_view(string_view_from_parts(rt_e->path_utf8, rt_e->path_length));
        rt_e->next_chain_index = (hash_table_find(&arc->hash_to_head_index, h_key, &prev_head) == ENGINE_RESULT_OK)
                                     ? (size_t)prev_head
                                     : VFS_ARCHIVE_NO_CHAIN_INDEX;
        status = hash_table_insert_or_assign(&arc->hash_to_head_index, h_key, (uint64_t)idx, NULL);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult vfs_backend_archive_create_from_bytes(
    Allocator *allocator, ByteSpan archive_blob, bool copy_blob_bytes, VfsBackendArchive **out_archive)
{
    VfsBackendArchive *arc = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (out_archive != NULL) {
        *out_archive = NULL;
    }
    if (allocator == NULL || out_archive == NULL || archive_blob.bytes == NULL || archive_blob.length_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = allocator_alloc_zeroed(allocator, sizeof(VfsBackendArchive), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&arc);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    arc->allocator = allocator;
    arc->blob_size_bytes = archive_blob.length_bytes;
    if (copy_blob_bytes) {
        status = allocator_alloc(allocator, archive_blob.length_bytes, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&arc->owned_blob_bytes);
        if (status != ENGINE_RESULT_OK) {
            EngineResult d_st = vfs_backend_archive_destroy(arc);
            (void)d_st;
            return status;
        }
        memcpy(arc->owned_blob_bytes, archive_blob.bytes, archive_blob.length_bytes);
        arc->blob_bytes = arc->owned_blob_bytes;
    } else {
        arc->blob_bytes = archive_blob.bytes;
    }
    status = parse_and_index_archive(arc);
    if (status != ENGINE_RESULT_OK) {
        EngineResult d_st = vfs_backend_archive_destroy(arc);
        (void)d_st;
        return status;
    }
    *out_archive = arc;
    return ENGINE_RESULT_OK;
}

EngineResult vfs_backend_archive_destroy(VfsBackendArchive *archive)
{
    Allocator *alloc = NULL;
    if (archive == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    alloc = archive->allocator;
    {
        EngineResult h_st = hash_table_destroy(&archive->hash_to_head_index);
        EngineResult e_st = allocator_free(alloc, archive->entries, archive->entry_count * sizeof(VfsArchiveRuntimeEntry));
        EngineResult b_st = allocator_free(
            alloc, archive->owned_blob_bytes, (archive->owned_blob_bytes != NULL) ? archive->blob_size_bytes : SIZE_ZERO);
        (void)h_st;
        (void)e_st;
        (void)b_st;
    }
    return allocator_free(alloc, archive, sizeof(VfsBackendArchive));
}

VfsBackend vfs_backend_archive_as_backend(VfsBackendArchive *archive)
{
    VfsBackend b = {0};
    if (archive != NULL) {
        b.vtable = &k_archive_vtable;
        b.backend_state = archive;
        b.is_read_only = true;
    }
    return b;
}

size_t vfs_backend_archive_entry_count(const VfsBackendArchive *archive)
{
    return (archive != NULL) ? archive->entry_count : SIZE_ZERO;
}
