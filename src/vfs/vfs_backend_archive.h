#ifndef VFS_VFS_BACKEND_ARCHIVE_H
#define VFS_VFS_BACKEND_ARCHIVE_H

#include <stdbool.h>
#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"
#include "vfs/vfs_archive_format.h"
#include "vfs/vfs_backend.h"

typedef struct VfsBackendArchive VfsBackendArchive;

ENGINE_NODISCARD EngineResult vfs_backend_archive_create_from_bytes(
    Allocator *allocator,
    ByteSpan archive_blob,
    bool copy_blob_bytes,
    VfsBackendArchive **out_archive);

ENGINE_NODISCARD EngineResult vfs_backend_archive_destroy(VfsBackendArchive *archive);

VfsBackend vfs_backend_archive_as_backend(VfsBackendArchive *archive);

size_t vfs_backend_archive_entry_count(const VfsBackendArchive *archive);

#endif
