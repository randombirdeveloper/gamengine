#include "vfs/vfs_backend.h"
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"

typedef struct VfsMemoryStreamState {
    Allocator *stream_allocator;
    size_t alloc_bytes;
    const uint8_t *data_bytes;
    size_t payload_size;
    size_t cursor;
    size_t *active_counter;
    const bool *fault_flag;
} VfsMemoryStreamState;

static EngineResult mem_stream_read(void *state_ptr, void *out_buf, size_t req_bytes, size_t *out_read)
{
    VfsMemoryStreamState *st = (VfsMemoryStreamState *)state_ptr;
    size_t avail = SIZE_ZERO;
    size_t to_copy = SIZE_ZERO;

    if (st == NULL || (st->fault_flag != NULL && *st->fault_flag)) {
        return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    }
    avail = (st->cursor < st->payload_size) ? (st->payload_size - st->cursor) : SIZE_ZERO;
    to_copy = (req_bytes < avail) ? req_bytes : avail;
    if (to_copy > SIZE_ZERO) {
        memcpy(out_buf, st->data_bytes + st->cursor, to_copy);
        st->cursor += to_copy;
    }
    *out_read = to_copy;
    return ENGINE_RESULT_OK;
}

static EngineResult mem_stream_seek(void *state_ptr, size_t byte_offset)
{
    VfsMemoryStreamState *st = (VfsMemoryStreamState *)state_ptr;
    if (st == NULL || (st->fault_flag != NULL && *st->fault_flag)) {
        return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    }
    if (byte_offset > st->payload_size) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    st->cursor = byte_offset;
    return ENGINE_RESULT_OK;
}

static EngineResult mem_stream_close(void *state_ptr)
{
    VfsMemoryStreamState *st = (VfsMemoryStreamState *)state_ptr;
    if (st == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (st->active_counter != NULL && *st->active_counter > SIZE_ZERO) {
        *st->active_counter -= SIZE_ONE;
    }
    return allocator_free(st->stream_allocator, st, st->alloc_bytes);
}

static const VfsStreamVTable k_memory_stream_vtable = {
    mem_stream_read,
    mem_stream_seek,
    mem_stream_close
};

EngineResult vfs_memory_stream_open(
    Allocator *stream_allocator,
    ByteSpan payload,
    bool copy_payload,
    size_t *active_stream_counter,
    const bool *fault_flag,
    VfsReadStream *out_stream)
{
    size_t extra_bytes = SIZE_ZERO;
    size_t alloc_bytes = SIZE_ZERO;
    VfsMemoryStreamState *st = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (out_stream != NULL) {
        *out_stream = (VfsReadStream)CORE_ZERO_INIT;
    }
    if (stream_allocator == NULL || out_stream == NULL ||
        (payload.bytes == NULL && payload.length_bytes > SIZE_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (fault_flag != NULL && *fault_flag) {
        return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    }
    extra_bytes = copy_payload ? payload.length_bytes : SIZE_ZERO;
    status = memory_add_size_checked(sizeof(VfsMemoryStreamState), extra_bytes, &alloc_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = allocator_alloc_zeroed(stream_allocator, alloc_bytes, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&st);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    st->stream_allocator = stream_allocator;
    st->alloc_bytes = alloc_bytes;
    st->payload_size = payload.length_bytes;
    st->active_counter = active_stream_counter;
    st->fault_flag = fault_flag;
    if (copy_payload && payload.length_bytes > SIZE_ZERO) {
        uint8_t *dst = (uint8_t *)(st + SIZE_ONE);
        memcpy(dst, payload.bytes, payload.length_bytes);
        st->data_bytes = dst;
    } else {
        st->data_bytes = payload.bytes;
    }
    if (active_stream_counter != NULL) {
        *active_stream_counter += SIZE_ONE;
    }

    out_stream->vtable = &k_memory_stream_vtable;
    out_stream->stream_state = st;
    out_stream->total_size_bytes = payload.length_bytes;
    out_stream->current_offset_bytes = SIZE_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult vfs_copy_span_to_allocator(
    Allocator *out_allocator,
    ByteSpan payload,
    uint8_t **out_bytes,
    size_t *out_size_bytes)
{
    uint8_t *copy_buf = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (out_allocator == NULL || out_bytes == NULL || out_size_bytes == NULL ||
        (payload.bytes == NULL && payload.length_bytes > SIZE_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (payload.length_bytes > SIZE_ZERO) {
        status = allocator_alloc(out_allocator, payload.length_bytes, MEMORY_MIN_ALIGNMENT_BYTES, (void **)&copy_buf);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
        memcpy(copy_buf, payload.bytes, payload.length_bytes);
    }
    *out_bytes = copy_buf;
    *out_size_bytes = payload.length_bytes;
    return ENGINE_RESULT_OK;
}

EngineResult vfs_backend_stat(const VfsBackend *backend, StringView relative_path, VfsEntryStat *out_stat)
{
    if (backend == NULL || backend->vtable == NULL || backend->vtable->stat_entry == NULL ||
        out_stat == NULL || string_view_is_empty(relative_path)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_stat = (VfsEntryStat)CORE_ZERO_INIT;
    return backend->vtable->stat_entry(backend->backend_state, relative_path, out_stat);
}

EngineResult vfs_backend_read_all(
    const VfsBackend *backend,
    StringView relative_path,
    Allocator *out_allocator,
    uint8_t **out_bytes,
    size_t *out_size_bytes)
{
    if (out_bytes != NULL) {
        *out_bytes = NULL;
    }
    if (out_size_bytes != NULL) {
        *out_size_bytes = SIZE_ZERO;
    }
    if (backend == NULL || backend->vtable == NULL || backend->vtable->read_entire_file == NULL ||
        out_allocator == NULL || out_bytes == NULL || out_size_bytes == NULL ||
        string_view_is_empty(relative_path)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return backend->vtable->read_entire_file(
        backend->backend_state, relative_path, out_allocator, out_bytes, out_size_bytes);
}

EngineResult vfs_backend_open_stream(
    const VfsBackend *backend,
    StringView relative_path,
    Allocator *stream_allocator,
    VfsReadStream *out_stream)
{
    if (out_stream != NULL) {
        *out_stream = (VfsReadStream)CORE_ZERO_INIT;
    }
    if (backend == NULL || backend->vtable == NULL || backend->vtable->open_read_stream == NULL ||
        stream_allocator == NULL || out_stream == NULL || string_view_is_empty(relative_path)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return backend->vtable->open_read_stream(
        backend->backend_state, relative_path, stream_allocator, out_stream);
}

EngineResult vfs_backend_write_atomic(const VfsBackend *backend, StringView relative_path, ByteSpan content)
{
    if (backend == NULL || backend->vtable == NULL || string_view_is_empty(relative_path)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (content.bytes == NULL && content.length_bytes > SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (backend->is_read_only || backend->vtable->write_atomic == NULL) {
        return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
    }
    return backend->vtable->write_atomic(backend->backend_state, relative_path, content);
}

EngineResult vfs_backend_destroy(VfsBackend *backend)
{
    EngineResult status = ENGINE_RESULT_OK;
    if (backend == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (backend->vtable != NULL && backend->vtable->destroy_backend != NULL) {
        status = backend->vtable->destroy_backend(backend->backend_state);
    }
    *backend = (VfsBackend)CORE_ZERO_INIT;
    return status;
}

EngineResult vfs_stream_read(
    VfsReadStream *stream,
    void *out_buffer,
    size_t requested_bytes,
    size_t *out_read_bytes)
{
    size_t read_count = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (out_read_bytes != NULL) {
        *out_read_bytes = SIZE_ZERO;
    }
    if (stream == NULL || stream->vtable == NULL || stream->vtable->read_bytes == NULL ||
        out_read_bytes == NULL || (requested_bytes > SIZE_ZERO && out_buffer == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (requested_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_OK;
    }
    status = stream->vtable->read_bytes(stream->stream_state, out_buffer, requested_bytes, &read_count);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    stream->current_offset_bytes += read_count;
    *out_read_bytes = read_count;
    return ENGINE_RESULT_OK;
}

EngineResult vfs_stream_seek(VfsReadStream *stream, size_t byte_offset)
{
    EngineResult status = ENGINE_RESULT_OK;
    if (stream == NULL || stream->vtable == NULL || stream->vtable->seek_offset == NULL ||
        byte_offset > stream->total_size_bytes) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = stream->vtable->seek_offset(stream->stream_state, byte_offset);
    if (status == ENGINE_RESULT_OK) {
        stream->current_offset_bytes = byte_offset;
    }
    return status;
}

EngineResult vfs_stream_close(VfsReadStream *stream)
{
    EngineResult status = ENGINE_RESULT_OK;
    if (stream == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (stream->vtable != NULL && stream->vtable->close_stream != NULL) {
        status = stream->vtable->close_stream(stream->stream_state);
    }
    *stream = (VfsReadStream)CORE_ZERO_INIT;
    return status;
}
