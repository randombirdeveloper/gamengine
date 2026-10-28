#ifndef VFS_VFS_BACKEND_MOCK_H
#define VFS_VFS_BACKEND_MOCK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"
#include "vfs/vfs_backend.h"

typedef struct VfsBackendMock VfsBackendMock;

ENGINE_NODISCARD EngineResult vfs_backend_mock_create(
    Allocator *allocator,
    bool is_read_only,
    VfsBackendMock **out_mock);

ENGINE_NODISCARD EngineResult vfs_backend_mock_destroy(VfsBackendMock *mock);

VfsBackend vfs_backend_mock_as_backend(VfsBackendMock *mock);

ENGINE_NODISCARD EngineResult vfs_backend_mock_put_file(
    VfsBackendMock *mock,
    StringView relative_path,
    ByteSpan content,
    uint64_t timestamp_ticks);

ENGINE_NODISCARD EngineResult vfs_backend_mock_touch_file(
    VfsBackendMock *mock,
    StringView relative_path,
    uint64_t timestamp_ticks);

void vfs_backend_mock_set_faults(
    VfsBackendMock *mock,
    bool fail_reads,
    bool fail_writes,
    bool fail_streams);

size_t vfs_backend_mock_file_count(const VfsBackendMock *mock);

size_t vfs_backend_mock_open_stream_count(const VfsBackendMock *mock);

#endif
