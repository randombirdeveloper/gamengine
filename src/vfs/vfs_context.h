#ifndef VFS_VFS_CONTEXT_H
#define VFS_VFS_CONTEXT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "containers/dense_array.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"
#include "vfs/vfs_backend.h"

typedef struct VfsContext {
    Allocator *allocator;
    DenseArray mounts;
} VfsContext;

ENGINE_NODISCARD EngineResult vfs_context_create(
    Allocator *allocator,
    VfsContext *out_context);

ENGINE_NODISCARD EngineResult vfs_context_destroy(VfsContext *context);

ENGINE_NODISCARD EngineResult vfs_context_mount(
    VfsContext *context,
    StringView scheme,
    int32_t priority,
    VfsBackend backend,
    bool transfer_ownership);

size_t vfs_context_mount_count(const VfsContext *context);

ENGINE_NODISCARD EngineResult vfs_context_stat(
    const VfsContext *context,
    StringView uri,
    VfsEntryStat *out_stat);

ENGINE_NODISCARD EngineResult vfs_context_read_entire_file(
    const VfsContext *context,
    StringView uri,
    Allocator *out_allocator,
    uint8_t **out_bytes,
    size_t *out_size_bytes);

ENGINE_NODISCARD EngineResult vfs_context_open_stream(
    const VfsContext *context,
    StringView uri,
    Allocator *stream_allocator,
    VfsReadStream *out_stream);

ENGINE_NODISCARD EngineResult vfs_context_write_atomic(
    VfsContext *context,
    StringView uri,
    ByteSpan content);

#endif
