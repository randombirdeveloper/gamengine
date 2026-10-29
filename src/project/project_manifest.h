#ifndef PROJECT_PROJECT_MANIFEST_H
#define PROJECT_PROJECT_MANIFEST_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "project/project_defs.h"

typedef struct ProjectManifest {
    char project_name[PROJECT_NAME_MAX_LEN];
    char author[PROJECT_AUTHOR_MAX_LEN];
    char default_scene_uri[PROJECT_URI_MAX_LEN];
    uint32_t engine_version_major;
    uint32_t engine_version_minor;
    uint32_t target_fps;
    uint32_t window_width;
    uint32_t window_height;
    ProjectDimensionMode dimension_mode;
} ProjectManifest;

ENGINE_NODISCARD ProjectManifest project_manifest_default(void);

ENGINE_NODISCARD EngineResult project_manifest_init(
    ProjectManifest *manifest,
    const char *name,
    const char *author,
    ProjectDimensionMode mode);

ENGINE_NODISCARD EngineResult project_manifest_serialize(
    const ProjectManifest *manifest,
    char *out_buffer,
    size_t buffer_capacity,
    size_t *out_written_bytes);

ENGINE_NODISCARD EngineResult project_manifest_deserialize(
    const char *buffer,
    size_t buffer_length,
    ProjectManifest *out_manifest);

#endif
