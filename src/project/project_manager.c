#include "project/project_manager.h"
#include <string.h>
#include "memory/memory_defs.h"

struct ProjectManager {
    Allocator *allocator;
    ProjectManifest manifest;
    ProjectStatus status;
    char root_dir[PROJECT_URI_MAX_LEN];
    bool is_dirty;
};

EngineResult project_manager_create(
    Allocator *allocator,
    ProjectManager **out_mgr)
{
    if (allocator == NULL || out_mgr == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_mgr = NULL;
    ProjectManager *mgr = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(ProjectManager), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&mgr);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    mgr->allocator = allocator;
    mgr->manifest = project_manifest_default();
    mgr->status = PROJECT_STATUS_UNLOADED;
    mgr->is_dirty = false;
    *out_mgr = mgr;
    return ENGINE_RESULT_OK;
}

EngineResult project_manager_destroy(
    ProjectManager *mgr)
{
    if (mgr == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *alloc = mgr->allocator;
    return allocator_free(alloc, mgr, sizeof(ProjectManager));
}

EngineResult project_manager_new_project(
    ProjectManager *mgr,
    const char *name,
    const char *author,
    ProjectDimensionMode mode,
    const char *root_dir)
{
    if (mgr == NULL || name == NULL || author == NULL || root_dir == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t root_len = strlen(root_dir);
    if (root_len == PROJECT_ZERO_SZ || root_len >= PROJECT_URI_MAX_LEN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = project_manifest_init(&mgr->manifest, name, author, mode);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    memset(mgr->root_dir, (int)PROJECT_ZERO_U32, PROJECT_URI_MAX_LEN);
    memcpy(mgr->root_dir, root_dir, root_len);
    mgr->status = PROJECT_STATUS_LOADED;
    mgr->is_dirty = true;
    return ENGINE_RESULT_OK;
}

EngineResult project_manager_open_project(
    ProjectManager *mgr,
    const char *manifest_buffer,
    size_t buffer_length)
{
    if (mgr == NULL || manifest_buffer == NULL || buffer_length == PROJECT_ZERO_SZ) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ProjectManifest m = {0};
    EngineResult res = project_manifest_deserialize(manifest_buffer, buffer_length, &m);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    mgr->manifest = m;
    mgr->status = PROJECT_STATUS_LOADED;
    mgr->is_dirty = false;
    return ENGINE_RESULT_OK;
}

EngineResult project_manager_save_project(
    ProjectManager *mgr,
    char *out_buffer,
    size_t capacity,
    size_t *out_written)
{
    if (mgr == NULL || out_buffer == NULL || out_written == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (mgr->status == PROJECT_STATUS_UNLOADED) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    EngineResult res = project_manifest_serialize(&mgr->manifest, out_buffer, capacity, out_written);
    if (res == ENGINE_RESULT_OK) {
        mgr->is_dirty = false;
    }
    return res;
}

EngineResult project_manager_close_project(
    ProjectManager *mgr)
{
    if (mgr == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    mgr->manifest = project_manifest_default();
    memset(mgr->root_dir, (int)PROJECT_ZERO_U32, PROJECT_URI_MAX_LEN);
    mgr->status = PROJECT_STATUS_UNLOADED;
    mgr->is_dirty = false;
    return ENGINE_RESULT_OK;
}

const ProjectManifest *project_manager_get_manifest(
    const ProjectManager *mgr)
{
    return (mgr != NULL) ? &mgr->manifest : NULL;
}

ProjectStatus project_manager_get_status(
    const ProjectManager *mgr)
{
    return (mgr != NULL) ? mgr->status : PROJECT_STATUS_UNLOADED;
}

bool project_manager_is_dirty(
    const ProjectManager *mgr)
{
    return (mgr != NULL) && mgr->is_dirty;
}
