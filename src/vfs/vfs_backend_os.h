#ifndef VFS_VFS_BACKEND_OS_H
#define VFS_VFS_BACKEND_OS_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"
#include "vfs/vfs_backend.h"

typedef struct VfsBackendOs VfsBackendOs;

ENGINE_NODISCARD EngineResult vfs_backend_os_create(
    Allocator *allocator,
    StringView root_directory,
    bool is_read_only,
    VfsBackendOs **out_os);

ENGINE_NODISCARD EngineResult vfs_backend_os_destroy(VfsBackendOs *os_backend);

VfsBackend vfs_backend_os_as_backend(VfsBackendOs *os_backend);

#endif
