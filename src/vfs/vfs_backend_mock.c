#include "vfs/vfs_backend_mock.h"
#include <string.h>
#include "containers/dense_array.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"
#include "vfs/vfs_defs.h"
#include "vfs/vfs_path.h"

typedef struct VfsMockFileEntry {
    char relative_path[VFS_MAX_RELATIVE_PATH_BYTES];
    size_t path_length;
    uint8_t *payload_bytes;
    size_t payload_size;
    uint64_t modified_timestamp_ticks;
} VfsMockFileEntry;

struct VfsBackendMock {
    Allocator *allocator;
    DenseArray files;
    size_t open_stream_count;
    uint64_t next_auto_timestamp;
    bool is_read_only;
    bool fail_reads;
    bool fail_writes;
    bool fail_streams;
};

static VfsMockFileEntry *find_mock_entry(VfsBackendMock *mock, StringView normalized_rel)
{
    size_t count = dense_array_count(&mock->files);
    size_t idx = INDEX_FIRST;

    for (idx = INDEX_FIRST; idx < count; idx += INDEX_STEP) {
        VfsMockFileEntry *entry = (VfsMockFileEntry *)dense_array_get_mutable(&mock->files, idx);
        if (string_view_equals(string_view_from_parts(entry->relative_path, entry->path_length), normalized_rel)) {
            return entry;
        }
    }
    return NULL;
}

static EngineResult resolve_mock_entry(
    VfsBackendMock *mock,
    StringView rel_path,
    bool check_read_fault,
    VfsMockFileEntry **out_entry)
{
    char norm[VFS_MAX_RELATIVE_PATH_BYTES] = {0};
    size_t norm_len = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (mock == NULL || out_entry == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = vfs_path_normalize_relative(rel_path, norm, sizeof(norm), &norm_len);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (check_read_fault && mock->fail_reads) {
        return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    }
    *out_entry = find_mock_entry(mock, string_view_from_parts(norm, norm_len));
    return (*out_entry != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_NOT_FOUND;
}

static EngineResult upsert_mock_file(
    VfsBackendMock *mock,
    StringView raw_relative,
    ByteSpan content,
    uint64_t timestamp_ticks)
{
    char norm_path[VFS_MAX_RELATIVE_PATH_BYTES] = {0};
    size_t norm_len = SIZE_ZERO;
    uint8_t *new_buf = NULL;
    VfsMockFileEntry *existing = NULL;
    VfsMockFileEntry fresh = {0};
    EngineResult status = ENGINE_RESULT_OK;

    if (mock == NULL || (content.bytes == NULL && content.length_bytes > SIZE_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = vfs_path_normalize_relative(raw_relative, norm_path, sizeof(norm_path), &norm_len);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (content.length_bytes > SIZE_ZERO) {
        status = allocator_alloc(mock->allocator, content.length_bytes, MEMORY_MIN_ALIGNMENT_BYTES, (void **)&new_buf);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
        memcpy(new_buf, content.bytes, content.length_bytes);
    }

    existing = find_mock_entry(mock, string_view_from_parts(norm_path, norm_len));
    if (existing != NULL) {
        EngineResult free_st = allocator_free(mock->allocator, existing->payload_bytes, existing->payload_size);
        (void)free_st;
        existing->payload_bytes = new_buf;
        existing->payload_size = content.length_bytes;
        existing->modified_timestamp_ticks = timestamp_ticks;
        return ENGINE_RESULT_OK;
    }

    memcpy(fresh.relative_path, norm_path, norm_len + SIZE_ONE);
    fresh.path_length = norm_len;
    fresh.payload_bytes = new_buf;
    fresh.payload_size = content.length_bytes;
    fresh.modified_timestamp_ticks = timestamp_ticks;
    status = dense_array_push_back(&mock->files, &fresh, NULL);
    if (status != ENGINE_RESULT_OK) {
        EngineResult free_st = allocator_free(mock->allocator, new_buf, content.length_bytes);
        (void)free_st;
    }
    return status;
}

static EngineResult mock_stat_entry(void *backend_state, StringView rel_path, VfsEntryStat *out_stat)
{
    VfsBackendMock *mock = (VfsBackendMock *)backend_state;
    VfsMockFileEntry *entry = NULL;
    EngineResult status = resolve_mock_entry(mock, rel_path, true, &entry);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    out_stat->exists = true;
    out_stat->is_writable = !mock->is_read_only;
    out_stat->size_bytes = entry->payload_size;
    out_stat->modified_timestamp_ticks = entry->modified_timestamp_ticks;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_read_entire_file(
    void *backend_state,
    StringView rel_path,
    Allocator *out_alloc,
    uint8_t **out_bytes,
    size_t *out_size)
{
    VfsBackendMock *mock = (VfsBackendMock *)backend_state;
    VfsMockFileEntry *entry = NULL;
    EngineResult status = resolve_mock_entry(mock, rel_path, true, &entry);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    return vfs_copy_span_to_allocator(
        out_alloc,
        byte_span_from_parts(entry->payload_bytes, entry->payload_size),
        out_bytes,
        out_size);
}

static EngineResult mock_open_stream(
    void *backend_state,
    StringView rel_path,
    Allocator *stream_alloc,
    VfsReadStream *out_stream)
{
    VfsBackendMock *mock = (VfsBackendMock *)backend_state;
    VfsMockFileEntry *entry = NULL;
    EngineResult status = resolve_mock_entry(mock, rel_path, true, &entry);

    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    return vfs_memory_stream_open(
        stream_alloc,
        byte_span_from_parts(entry->payload_bytes, entry->payload_size),
        true,
        &mock->open_stream_count,
        &mock->fail_streams,
        out_stream);
}

static EngineResult mock_write_atomic(void *backend_state, StringView rel_path, ByteSpan content)
{
    VfsBackendMock *mock = (VfsBackendMock *)backend_state;
    uint64_t ts = U64_ZERO;
    if (mock == NULL || mock->is_read_only || mock->fail_writes) {
        return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    }
    ts = mock->next_auto_timestamp;
    mock->next_auto_timestamp += U64_ONE;
    return upsert_mock_file(mock, rel_path, content, ts);
}

static EngineResult mock_destroy_cb(void *backend_state)
{
    return vfs_backend_mock_destroy((VfsBackendMock *)backend_state);
}

static const VfsBackendVTable k_mock_backend_vtable = {
    mock_stat_entry, mock_read_entire_file, mock_open_stream, mock_write_atomic, mock_destroy_cb
};

EngineResult vfs_backend_mock_create(Allocator *allocator, bool is_read_only, VfsBackendMock **out_mock)
{
    VfsBackendMock *mock = NULL;
    DenseArrayConfig cfg = {0};
    EngineResult status = ENGINE_RESULT_OK;

    if (out_mock != NULL) {
        *out_mock = NULL;
    }
    if (allocator == NULL || out_mock == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = allocator_alloc_zeroed(allocator, sizeof(VfsBackendMock), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&mock);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    cfg.element_stride_bytes = sizeof(VfsMockFileEntry);
    cfg.element_alignment_bytes = MEMORY_PTR_ALIGNMENT_BYTES;
    cfg.initial_capacity = VFS_MOCK_INITIAL_FILE_CAPACITY;
    status = dense_array_create(allocator, &cfg, &mock->files);
    if (status != ENGINE_RESULT_OK) {
        EngineResult cleanup = allocator_free(allocator, mock, sizeof(VfsBackendMock));
        (void)cleanup;
        return status;
    }
    mock->allocator = allocator;
    mock->is_read_only = is_read_only;
    mock->next_auto_timestamp = U64_ONE;
    *out_mock = mock;
    return ENGINE_RESULT_OK;
}

EngineResult vfs_backend_mock_destroy(VfsBackendMock *mock)
{
    Allocator *alloc = NULL;
    size_t count = SIZE_ZERO;
    size_t idx = INDEX_FIRST;
    EngineResult arr_st = ENGINE_RESULT_OK;

    if (mock == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    alloc = mock->allocator;
    count = dense_array_count(&mock->files);
    for (idx = INDEX_FIRST; idx < count; idx += INDEX_STEP) {
        VfsMockFileEntry *entry = (VfsMockFileEntry *)dense_array_get_mutable(&mock->files, idx);
        EngineResult free_st = allocator_free(alloc, entry->payload_bytes, entry->payload_size);
        (void)free_st;
    }
    arr_st = dense_array_destroy(&mock->files);
    (void)arr_st;
    return allocator_free(alloc, mock, sizeof(VfsBackendMock));
}

VfsBackend vfs_backend_mock_as_backend(VfsBackendMock *mock)
{
    VfsBackend b = {0};
    if (mock != NULL) {
        b.vtable = &k_mock_backend_vtable;
        b.backend_state = mock;
        b.is_read_only = mock->is_read_only;
    }
    return b;
}

EngineResult vfs_backend_mock_put_file(
    VfsBackendMock *mock,
    StringView relative_path,
    ByteSpan content,
    uint64_t timestamp_ticks)
{
    if (mock != NULL && timestamp_ticks >= mock->next_auto_timestamp) {
        mock->next_auto_timestamp = timestamp_ticks + U64_ONE;
    }
    return upsert_mock_file(mock, relative_path, content, timestamp_ticks);
}

EngineResult vfs_backend_mock_touch_file(VfsBackendMock *mock, StringView relative_path, uint64_t timestamp_ticks)
{
    VfsMockFileEntry *entry = NULL;
    EngineResult status = resolve_mock_entry(mock, relative_path, false, &entry);
    if (status == ENGINE_RESULT_OK) {
        entry->modified_timestamp_ticks = timestamp_ticks;
    }
    return status;
}

void vfs_backend_mock_set_faults(VfsBackendMock *mock, bool fail_reads, bool fail_writes, bool fail_streams)
{
    if (mock != NULL) {
        mock->fail_reads = fail_reads;
        mock->fail_writes = fail_writes;
        mock->fail_streams = fail_streams;
    }
}

size_t vfs_backend_mock_file_count(const VfsBackendMock *mock)
{
    return (mock != NULL) ? dense_array_count(&mock->files) : SIZE_ZERO;
}

size_t vfs_backend_mock_open_stream_count(const VfsBackendMock *mock)
{
    return (mock != NULL) ? mock->open_stream_count : SIZE_ZERO;
}
