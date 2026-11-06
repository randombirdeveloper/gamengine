#ifndef PROJECT_PROJECT_MANIFEST_H
#define PROJECT_PROJECT_MANIFEST_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "project/project_defs.h"

typedef struct ProjectManifestWindow {
    uint32_t width;
    uint32_t height;
    bool fullscreen;
} ProjectManifestWindow;

typedef struct ProjectManifest {
    uint32_t schema_version;
    char project_id[PROJECT_ID_MAX_LEN];
    char project_name[PROJECT_NAME_MAX_LEN];
    char author[PROJECT_AUTHOR_MAX_LEN];
    char game_version[PROJECT_VERSION_STRING_MAX_LEN];
    char required_engine_version[PROJECT_VERSION_STRING_MAX_LEN];
    char game_module[PROJECT_MODULE_MAX_LEN];
    uint32_t game_module_abi;
    char default_locale[PROJECT_LOCALE_MAX_LEN];
    char fallback_locale[PROJECT_LOCALE_MAX_LEN];
    uint32_t target_fps;
    ProjectManifestWindow window;
    char start_scene[PROJECT_URI_MAX_LEN];
    char vfs_root[PROJECT_PATH_MAX_LEN];
    uint32_t save_schema_version;
    char extra_json[PROJECT_EXTRA_JSON_MAX_LEN];
    size_t extra_json_length;
    uint32_t engine_version_major;
    uint32_t engine_version_minor;
    char default_scene_uri[PROJECT_URI_MAX_LEN];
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

ENGINE_NODISCARD EngineResult project_manifest_validate(
    const ProjectManifest *manifest);

ENGINE_NODISCARD EngineResult project_manifest_validate_engine_version(
    const ProjectManifest *manifest,
    const char *expected_version);

ENGINE_NODISCARD EngineResult project_manifest_validate_module_abi(
    const ProjectManifest *manifest,
    uint32_t expected_abi);

ENGINE_NODISCARD EngineResult project_manifest_validate_save_version(
    const ProjectManifest *manifest,
    uint32_t max_supported_save_version);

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
