#ifndef PROJECT_PROJECT_MANAGER_H
#define PROJECT_PROJECT_MANAGER_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "project/project_manifest.h"

typedef struct ProjectManager ProjectManager;

ENGINE_NODISCARD EngineResult project_manager_create(
    Allocator *allocator,
    ProjectManager **out_mgr);

ENGINE_NODISCARD EngineResult project_manager_destroy(
    ProjectManager *mgr);

ENGINE_NODISCARD EngineResult project_manager_new_project(
    ProjectManager *mgr,
    const char *name,
    const char *author,
    ProjectDimensionMode mode,
    const char *root_dir);

ENGINE_NODISCARD EngineResult project_manager_open_project(
    ProjectManager *mgr,
    const char *manifest_buffer,
    size_t buffer_length);

ENGINE_NODISCARD EngineResult project_manager_save_project(
    ProjectManager *mgr,
    char *out_buffer,
    size_t capacity,
    size_t *out_written);

ENGINE_NODISCARD EngineResult project_manager_close_project(
    ProjectManager *mgr);

ENGINE_NODISCARD const ProjectManifest *project_manager_get_manifest(
    const ProjectManager *mgr);

ENGINE_NODISCARD ProjectStatus project_manager_get_status(
    const ProjectManager *mgr);

ENGINE_NODISCARD bool project_manager_is_dirty(
    const ProjectManager *mgr);

#endif
