#include "vfs/vfs_context.h"
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"
#include "vfs/vfs_defs.h"
#include "vfs/vfs_path.h"

typedef struct VfsMountRecord {
    char scheme[VFS_MAX_SCHEME_BYTES];
    size_t scheme_length;
    int32_t priority;
    VfsBackend backend;
    bool owns_backend;
} VfsMountRecord;

typedef EngineResult (*VfsMountProbeFn)(
    const VfsBackend *backend,
    StringView relative_path,
    void *probe_state);

typedef struct VfsReadAllProbe {
    Allocator *out_allocator;
    uint8_t **out_bytes;
    size_t *out_size_bytes;
} VfsReadAllProbe;

typedef struct VfsOpenStreamProbe {
    Allocator *stream_allocator;
    VfsReadStream *out_stream;
} VfsOpenStreamProbe;

static bool mount_matches_scheme(const VfsMountRecord *record, StringView scheme)
{
    StringView rec_view = string_view_from_parts(record->scheme, record->scheme_length);
    return string_view_equals(rec_view, scheme);
}

static EngineResult parse_context_uri(
    const VfsContext *context,
    StringView uri,
    VfsParsedUri *out_parsed,
    StringView *out_scheme,
    StringView *out_rel)
{
    EngineResult status = (context != NULL) ? vfs_path_parse_uri(uri, out_parsed) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status == ENGINE_RESULT_OK) {
        *out_scheme = vfs_parsed_uri_scheme_view(out_parsed);
        *out_rel = vfs_parsed_uri_relative_view(out_parsed);
    }
    return status;
}

static EngineResult dispatch_read_across_mounts(
    const VfsContext *context,
    StringView uri,
    VfsMountProbeFn probe_fn,
    void *probe_state)
{
    VfsParsedUri parsed = {0};
    StringView scheme = {0};
    StringView rel = {0};
    bool scheme_found = false;
    EngineResult status = parse_context_uri(context, uri, &parsed, &scheme, &rel);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    for (size_t idx = INDEX_FIRST; idx < dense_array_count(&context->mounts); idx += INDEX_STEP) {
        const VfsMountRecord *rec = (const VfsMountRecord *)dense_array_get_const(&context->mounts, idx);
        if (mount_matches_scheme(rec, scheme)) {
            scheme_found = true;
            status = probe_fn(&rec->backend, rel, probe_state);
            if (status == ENGINE_RESULT_OK) {
                return ENGINE_RESULT_OK;
            }
            if (status != ENGINE_RESULT_ERR_NOT_FOUND) {
                return status;
            }
        }
    }
    return scheme_found ? ENGINE_RESULT_ERR_NOT_FOUND : ENGINE_RESULT_ERR_VFS_MOUNT_NOT_FOUND;
}

static void sort_mounts_descending(DenseArray *mounts)
{
    size_t count = dense_array_count(mounts);
    for (size_t idx = INDEX_SECOND; idx < count; idx += INDEX_STEP) {
        VfsMountRecord key_rec = *(const VfsMountRecord *)dense_array_get_const(mounts, idx);
        size_t pos = idx;
        while (pos > INDEX_FIRST) {
            const VfsMountRecord *prev = (const VfsMountRecord *)dense_array_get_const(mounts, pos - SIZE_ONE);
            if (prev->priority >= key_rec.priority) {
                break;
            }
            *(VfsMountRecord *)dense_array_get_mutable(mounts, pos) = *prev;
            pos -= SIZE_ONE;
        }
        *(VfsMountRecord *)dense_array_get_mutable(mounts, pos) = key_rec;
    }
}

EngineResult vfs_context_create(Allocator *allocator, VfsContext *out_context)
{
    DenseArrayConfig cfg = {sizeof(VfsMountRecord), MEMORY_PTR_ALIGNMENT_BYTES, VFS_INITIAL_MOUNT_CAPACITY};
    EngineResult status = ENGINE_RESULT_OK;
    if (allocator == NULL || out_context == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_context = (VfsContext)CORE_ZERO_INIT;
    status = dense_array_create(allocator, &cfg, &out_context->mounts);
    if (status == ENGINE_RESULT_OK) {
        out_context->allocator = allocator;
    }
    return status;
}

EngineResult vfs_context_destroy(VfsContext *context)
{
    size_t count = SIZE_ZERO;
    EngineResult first_err = ENGINE_RESULT_OK;
    EngineResult arr_status = ENGINE_RESULT_OK;
    if (context == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    count = dense_array_count(&context->mounts);
    for (size_t idx = INDEX_FIRST; idx < count; idx += INDEX_STEP) {
        size_t rev_idx = (count - SIZE_ONE) - idx;
        VfsMountRecord *rec = (VfsMountRecord *)dense_array_get_mutable(&context->mounts, rev_idx);
        if (rec != NULL && rec->owns_backend) {
            EngineResult b_status = vfs_backend_destroy(&rec->backend);
            if (b_status != ENGINE_RESULT_OK && first_err == ENGINE_RESULT_OK) {
                first_err = b_status;
            }
        }
    }
    arr_status = dense_array_destroy(&context->mounts);
    *context = (VfsContext)CORE_ZERO_INIT;
    return (first_err != ENGINE_RESULT_OK) ? first_err : arr_status;
}

EngineResult vfs_context_mount(
    VfsContext *context, StringView scheme, int32_t priority, VfsBackend backend, bool transfer_ownership)
{
    VfsMountRecord record = {0};
    EngineResult status = (context != NULL && backend.vtable != NULL)
                              ? vfs_path_validate_scheme(scheme)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    memcpy(record.scheme, scheme.bytes, scheme.length_bytes);
    record.scheme[scheme.length_bytes] = CHAR_NULL_TERMINATOR;
    record.scheme_length = scheme.length_bytes;
    record.priority = priority;
    record.backend = backend;
    record.owns_backend = transfer_ownership;
    status = dense_array_push_back(&context->mounts, &record, NULL);
    if (status == ENGINE_RESULT_OK) {
        sort_mounts_descending(&context->mounts);
    }
    return status;
}

size_t vfs_context_mount_count(const VfsContext *context)
{
    return (context != NULL) ? dense_array_count(&context->mounts) : SIZE_ZERO;
}

static EngineResult probe_stat(const VfsBackend *backend, StringView rel, void *state)
{
    VfsEntryStat candidate = {0};
    EngineResult status = vfs_backend_stat(backend, rel, &candidate);
    if (status == ENGINE_RESULT_OK) {
        if (!candidate.exists) {
            return ENGINE_RESULT_ERR_NOT_FOUND;
        }
        *(VfsEntryStat *)state = candidate;
    }
    return status;
}

EngineResult vfs_context_stat(const VfsContext *context, StringView uri, VfsEntryStat *out_stat)
{
    if (out_stat == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_stat = (VfsEntryStat)CORE_ZERO_INIT;
    return dispatch_read_across_mounts(context, uri, probe_stat, out_stat);
}

static EngineResult probe_read_all(const VfsBackend *backend, StringView rel, void *state)
{
    VfsReadAllProbe *probe = (VfsReadAllProbe *)state;
    return vfs_backend_read_all(backend, rel, probe->out_allocator, probe->out_bytes, probe->out_size_bytes);
}

EngineResult vfs_context_read_entire_file(
    const VfsContext *context, StringView uri, Allocator *out_allocator,
    uint8_t **out_bytes, size_t *out_size_bytes)
{
    VfsReadAllProbe probe = {out_allocator, out_bytes, out_size_bytes};
    if (out_bytes != NULL) {
        *out_bytes = NULL;
    }
    if (out_size_bytes != NULL) {
        *out_size_bytes = SIZE_ZERO;
    }
    if (out_allocator == NULL || out_bytes == NULL || out_size_bytes == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return dispatch_read_across_mounts(context, uri, probe_read_all, &probe);
}

static EngineResult probe_open_stream(const VfsBackend *backend, StringView rel, void *state)
{
    VfsOpenStreamProbe *probe = (VfsOpenStreamProbe *)state;
    return vfs_backend_open_stream(backend, rel, probe->stream_allocator, probe->out_stream);
}

EngineResult vfs_context_open_stream(
    const VfsContext *context, StringView uri, Allocator *stream_allocator, VfsReadStream *out_stream)
{
    VfsOpenStreamProbe probe = {stream_allocator, out_stream};
    if (out_stream != NULL) {
        *out_stream = (VfsReadStream)CORE_ZERO_INIT;
    }
    if (stream_allocator == NULL || out_stream == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return dispatch_read_across_mounts(context, uri, probe_open_stream, &probe);
}

EngineResult vfs_context_write_atomic(VfsContext *context, StringView uri, ByteSpan content)
{
    VfsParsedUri parsed = {0};
    StringView scheme = {0};
    StringView rel = {0};
    bool scheme_found = false;
    EngineResult status = parse_context_uri(context, uri, &parsed, &scheme, &rel);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    for (size_t idx = INDEX_FIRST; idx < dense_array_count(&context->mounts); idx += INDEX_STEP) {
        const VfsMountRecord *rec = (const VfsMountRecord *)dense_array_get_const(&context->mounts, idx);
        if (mount_matches_scheme(rec, scheme)) {
            scheme_found = true;
            if (!rec->backend.is_read_only) {
                return vfs_backend_write_atomic(&rec->backend, rel, content);
            }
        }
    }
    return scheme_found ? ENGINE_RESULT_ERR_VFS_IO_FAILURE : ENGINE_RESULT_ERR_VFS_MOUNT_NOT_FOUND;
}
