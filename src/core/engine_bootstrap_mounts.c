#include "core/engine_bootstrap_mounts.h"
#include "core/core_defs.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_backend_os.h"
#include "vfs/vfs_defs.h"
#include "vfs/vfs_path.h"

static EngineResult mount_overlay(EngineBootstrap *bootstrap, const char *scheme)
{
    VfsBackendMock *mock = NULL;
    EngineResult status = vfs_backend_mock_create(bootstrap->allocator, false, &mock);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = vfs_context_mount(&bootstrap->vfs, string_view_from_cstr(scheme), (int32_t)COUNT_ONE,
        vfs_backend_mock_as_backend(mock), true);
    if (status != ENGINE_RESULT_OK) { engine_result_ignore(vfs_backend_mock_destroy(mock)); }
    return status;
}

static EngineResult mount_directory(EngineBootstrap *bootstrap, const char *scheme, StringView directory, bool isolate_writes)
{
    VfsBackendOs *backend = NULL;
    EngineResult status = vfs_backend_os_create(bootstrap->allocator, directory, isolate_writes, &backend);
    if (status == ENGINE_RESULT_ERR_OUT_OF_MEMORY) { return status; }
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_mount(&bootstrap->vfs, string_view_from_cstr(scheme), ENGINE_BOOTSTRAP_MOUNT_PRIORITY,
            vfs_backend_os_as_backend(backend), true);
        if (status != ENGINE_RESULT_OK) { engine_result_ignore(vfs_backend_os_destroy(backend)); return status; }
    }
    if (isolate_writes || backend == NULL) { return mount_overlay(bootstrap, scheme); }
    return ENGINE_RESULT_OK;
}

EngineResult engine_bootstrap_mount_defaults(EngineBootstrap *bootstrap, bool isolate_writes)
{
    if (bootstrap == NULL || bootstrap->allocator == NULL || !bootstrap->has_vfs) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    static const struct { const char *scheme; const char *directory; } mounts[] = {
        {ENGINE_BOOTSTRAP_SCHEME_CONFIG, ENGINE_BOOTSTRAP_PATH_CONFIG},
        {ENGINE_BOOTSTRAP_SCHEME_MANIFESTS, ENGINE_BOOTSTRAP_PATH_MANIFESTS},
        {ENGINE_BOOTSTRAP_SCHEME_LOCALES, ENGINE_BOOTSTRAP_PATH_LOCALES},
        {ENGINE_BOOTSTRAP_SCHEME_ASSETS, ENGINE_BOOTSTRAP_PATH_ASSETS},
        {ENGINE_BOOTSTRAP_SCHEME_SCENES, ENGINE_BOOTSTRAP_PATH_SCENES},
        {ENGINE_BOOTSTRAP_SCHEME_SHADERS, ENGINE_BOOTSTRAP_PATH_SHADERS},
        {ENGINE_BOOTSTRAP_SCHEME_SCRIPTS, ENGINE_BOOTSTRAP_PATH_SCRIPTS},
        {ENGINE_BOOTSTRAP_SCHEME_PREFABS, ENGINE_BOOTSTRAP_PATH_PREFABS},
        {ENGINE_BOOTSTRAP_SCHEME_USER, ENGINE_BOOTSTRAP_PATH_USER}
    };
    for (size_t index = INDEX_FIRST; index < sizeof(mounts) / sizeof(mounts[INDEX_FIRST]); index += INDEX_STEP) {
        EngineResult status = mount_directory(bootstrap, mounts[index].scheme,
            string_view_from_cstr(mounts[index].directory), isolate_writes);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}

EngineResult engine_bootstrap_mount_project(EngineBootstrap *bootstrap, StringView project_root, bool isolate_writes)
{
    if (bootstrap == NULL || bootstrap->allocator == NULL || !bootstrap->has_vfs || string_view_is_empty(project_root)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult status = mount_directory(bootstrap, ENGINE_BOOTSTRAP_SCHEME_PROJECT, project_root, isolate_writes);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = mount_directory(bootstrap, ENGINE_BOOTSTRAP_SCHEME_ENGINE,
        string_view_from_cstr(ENGINE_BOOTSTRAP_PATH_ENGINE), true);
    if (status != ENGINE_RESULT_OK) { return status; }
    static const struct { const char *scheme; const char *relative_path; } mounts[] = {
        {ENGINE_BOOTSTRAP_SCHEME_CONFIG, ENGINE_BOOTSTRAP_PATH_CONFIG},
        {ENGINE_BOOTSTRAP_SCHEME_MANIFESTS, ENGINE_BOOTSTRAP_PATH_MANIFESTS},
        {ENGINE_BOOTSTRAP_SCHEME_LOCALES, ENGINE_BOOTSTRAP_PATH_LOCALES},
        {ENGINE_BOOTSTRAP_SCHEME_ASSETS, ENGINE_BOOTSTRAP_PATH_ASSETS},
        {ENGINE_BOOTSTRAP_SCHEME_SCENES, ENGINE_BOOTSTRAP_PATH_SCENES},
        {ENGINE_BOOTSTRAP_SCHEME_SHADERS, ENGINE_BOOTSTRAP_PATH_SHADERS},
        {ENGINE_BOOTSTRAP_SCHEME_SCRIPTS, ENGINE_BOOTSTRAP_PATH_SCRIPTS},
        {ENGINE_BOOTSTRAP_SCHEME_PREFABS, ENGINE_BOOTSTRAP_PATH_PREFABS},
        {ENGINE_BOOTSTRAP_SCHEME_USER, ENGINE_BOOTSTRAP_PATH_USER}
    };
    for (size_t index = INDEX_FIRST; index < sizeof(mounts) / sizeof(mounts[INDEX_FIRST]); index += INDEX_STEP) {
        char path[VFS_MAX_OS_PATH_BYTES] = {0};
        size_t path_length = SIZE_ZERO;
        status = vfs_path_join_os(project_root, string_view_from_cstr(mounts[index].relative_path),
            path, sizeof(path), &path_length);
        if (status == ENGINE_RESULT_OK) {
            status = mount_directory(bootstrap, mounts[index].scheme,
                string_view_from_parts(path, path_length), isolate_writes);
        }
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}
