#ifndef VFS_VFS_BACKEND_H
#define VFS_VFS_BACKEND_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"

typedef struct VfsEntryStat {
    bool exists;
    bool is_writable;
    size_t size_bytes;
    uint64_t modified_timestamp_ticks;
} VfsEntryStat;

typedef struct VfsStreamVTable {
    EngineResult (*read_bytes)(
        void *stream_state,
        void *out_buffer,
        size_t requested_bytes,
        size_t *out_read_bytes);
    EngineResult (*seek_offset)(void *stream_state, size_t byte_offset);
    EngineResult (*close_stream)(void *stream_state);
} VfsStreamVTable;

typedef struct VfsReadStream {
    const VfsStreamVTable *vtable;
    void *stream_state;
    size_t total_size_bytes;
    size_t current_offset_bytes;
} VfsReadStream;

typedef struct VfsBackendVTable {
    EngineResult (*stat_entry)(
        void *backend_state,
        StringView relative_path,
        VfsEntryStat *out_stat);
    EngineResult (*read_entire_file)(
        void *backend_state,
        StringView relative_path,
        Allocator *out_allocator,
        uint8_t **out_bytes,
        size_t *out_size_bytes);
    EngineResult (*open_read_stream)(
        void *backend_state,
        StringView relative_path,
        Allocator *stream_allocator,
        VfsReadStream *out_stream);
    EngineResult (*write_atomic)(
        void *backend_state,
        StringView relative_path,
        ByteSpan content);
    EngineResult (*destroy_backend)(void *backend_state);
} VfsBackendVTable;

typedef struct VfsBackend {
    const VfsBackendVTable *vtable;
    void *backend_state;
    bool is_read_only;
} VfsBackend;

ENGINE_NODISCARD EngineResult vfs_backend_stat(
    const VfsBackend *backend,
    StringView relative_path,
    VfsEntryStat *out_stat);

ENGINE_NODISCARD EngineResult vfs_backend_read_all(
    const VfsBackend *backend,
    StringView relative_path,
    Allocator *out_allocator,
    uint8_t **out_bytes,
    size_t *out_size_bytes);

ENGINE_NODISCARD EngineResult vfs_backend_open_stream(
    const VfsBackend *backend,
    StringView relative_path,
    Allocator *stream_allocator,
    VfsReadStream *out_stream);

ENGINE_NODISCARD EngineResult vfs_backend_write_atomic(
    const VfsBackend *backend,
    StringView relative_path,
    ByteSpan content);

ENGINE_NODISCARD EngineResult vfs_backend_destroy(VfsBackend *backend);

ENGINE_NODISCARD EngineResult vfs_stream_read(
    VfsReadStream *stream,
    void *out_buffer,
    size_t requested_bytes,
    size_t *out_read_bytes);

ENGINE_NODISCARD EngineResult vfs_stream_seek(
    VfsReadStream *stream,
    size_t byte_offset);

ENGINE_NODISCARD EngineResult vfs_stream_close(VfsReadStream *stream);

ENGINE_NODISCARD EngineResult vfs_memory_stream_open(
    Allocator *stream_allocator,
    ByteSpan payload,
    bool copy_payload,
    size_t *active_stream_counter,
    const bool *fault_flag,
    VfsReadStream *out_stream);

ENGINE_NODISCARD EngineResult vfs_copy_span_to_allocator(
    Allocator *out_allocator,
    ByteSpan payload,
    uint8_t **out_bytes,
    size_t *out_size_bytes);

#endif
