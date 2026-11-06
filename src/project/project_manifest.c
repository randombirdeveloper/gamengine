#include "project/project_manifest.h"
#include <string.h>
#include "core/core_defs.h"
#include "project/project_manifest_json.h"

ProjectManifest project_manifest_default(void)
{
    ProjectManifest m = {0};
    m.schema_version = PROJECT_SCHEMA_VERSION_3;
    memcpy(m.project_id, PROJECT_DEFAULT_ID, sizeof(PROJECT_DEFAULT_ID));
    memcpy(m.project_name, PROJECT_DEFAULT_NAME, sizeof(PROJECT_DEFAULT_NAME));
    memcpy(m.author, PROJECT_DEFAULT_AUTHOR, sizeof(PROJECT_DEFAULT_AUTHOR));
    memcpy(m.game_version, PROJECT_DEFAULT_GAME_VERSION, sizeof(PROJECT_DEFAULT_GAME_VERSION));
    memcpy(m.required_engine_version, PROJECT_DEFAULT_ENGINE_VERSION, sizeof(PROJECT_DEFAULT_ENGINE_VERSION));
    memcpy(m.game_module, PROJECT_DEFAULT_MODULE, sizeof(PROJECT_DEFAULT_MODULE));
    m.game_module_abi = PROJECT_DEFAULT_MODULE_ABI;
    memcpy(m.default_locale, PROJECT_DEFAULT_LOCALE, sizeof(PROJECT_DEFAULT_LOCALE));
    memcpy(m.fallback_locale, PROJECT_DEFAULT_FALLBACK_LOCALE, sizeof(PROJECT_DEFAULT_FALLBACK_LOCALE));
    m.target_fps = PROJECT_DEFAULT_FPS;
    m.window.width = PROJECT_DEFAULT_WIDTH;
    m.window.height = PROJECT_DEFAULT_HEIGHT;
    m.window.fullscreen = PROJECT_DEFAULT_FULLSCREEN;
    memcpy(m.start_scene, PROJECT_DEFAULT_SCENE, sizeof(PROJECT_DEFAULT_SCENE));
    memcpy(m.vfs_root, PROJECT_DEFAULT_VFS_ROOT, sizeof(PROJECT_DEFAULT_VFS_ROOT));
    m.save_schema_version = PROJECT_DEFAULT_SAVE_SCHEMA;
    m.engine_version_major = PROJECT_VERSION_MAJOR;
    m.engine_version_minor = PROJECT_VERSION_MINOR;
    m.window_width = PROJECT_DEFAULT_WIDTH;
    m.window_height = PROJECT_DEFAULT_HEIGHT;
    memcpy(m.default_scene_uri, PROJECT_DEFAULT_SCENE, sizeof(PROJECT_DEFAULT_SCENE));
    m.dimension_mode = PROJECT_DIMENSION_2D;
    return m;
}

EngineResult project_manifest_init(
    ProjectManifest *manifest,
    const char *name,
    const char *author,
    ProjectDimensionMode mode)
{
    if (manifest == NULL || name == NULL || author == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t name_len = strlen(name);
    size_t author_len = strlen(author);
    if (name_len == PROJECT_ZERO_SZ || name_len >= PROJECT_NAME_MAX_LEN ||
        author_len == PROJECT_ZERO_SZ || author_len >= PROJECT_AUTHOR_MAX_LEN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *manifest = project_manifest_default();
    memset(manifest->project_name, (int)PROJECT_ZERO_U32, PROJECT_NAME_MAX_LEN);
    memset(manifest->author, (int)PROJECT_ZERO_U32, PROJECT_AUTHOR_MAX_LEN);
    memcpy(manifest->project_name, name, name_len);
    memcpy(manifest->author, author, author_len);
    manifest->dimension_mode = mode;
    return ENGINE_RESULT_OK;
}

EngineResult project_manifest_validate(
    const ProjectManifest *manifest)
{
    if (manifest == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (manifest->schema_version != PROJECT_SCHEMA_VERSION_3) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    if (manifest->project_id[PROJECT_ZERO_SZ] == CHAR_NULL_TERMINATOR ||
        manifest->project_name[PROJECT_ZERO_SZ] == CHAR_NULL_TERMINATOR ||
        manifest->game_version[PROJECT_ZERO_SZ] == CHAR_NULL_TERMINATOR ||
        manifest->required_engine_version[PROJECT_ZERO_SZ] == CHAR_NULL_TERMINATOR ||
        manifest->game_module[PROJECT_ZERO_SZ] == CHAR_NULL_TERMINATOR ||
        manifest->game_module_abi != PROJECT_REQUIRED_MODULE_ABI_CANONICAL ||
        manifest->default_locale[PROJECT_ZERO_SZ] == CHAR_NULL_TERMINATOR ||
        manifest->fallback_locale[PROJECT_ZERO_SZ] == CHAR_NULL_TERMINATOR ||
        manifest->target_fps == PROJECT_ZERO_U32 ||
        manifest->window.width == PROJECT_ZERO_U32 ||
        manifest->window.height == PROJECT_ZERO_U32 ||
        manifest->start_scene[PROJECT_ZERO_SZ] == CHAR_NULL_TERMINATOR ||
        manifest->vfs_root[PROJECT_ZERO_SZ] == CHAR_NULL_TERMINATOR ||
        manifest->save_schema_version < PROJECT_ONE_U32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult project_manifest_validate_engine_version(
    const ProjectManifest *manifest,
    const char *expected_version)
{
    if (manifest == NULL || expected_version == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (strcmp(manifest->required_engine_version, expected_version) != I32_ZERO) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    return ENGINE_RESULT_OK;
}

EngineResult project_manifest_validate_module_abi(
    const ProjectManifest *manifest,
    uint32_t expected_abi)
{
    if (manifest == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (manifest->game_module_abi != expected_abi) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    return ENGINE_RESULT_OK;
}

EngineResult project_manifest_validate_save_version(
    const ProjectManifest *manifest,
    uint32_t max_supported_save_version)
{
    if (manifest == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (manifest->save_schema_version < PROJECT_ONE_U32 ||
        manifest->save_schema_version > max_supported_save_version) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    return ENGINE_RESULT_OK;
}

EngineResult project_manifest_serialize(
    const ProjectManifest *manifest,
    char *out_buffer,
    size_t buffer_capacity,
    size_t *out_written_bytes)
{
    if (manifest == NULL || out_buffer == NULL || out_written_bytes == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return project_manifest_json_write(manifest, out_buffer, buffer_capacity, out_written_bytes);
}

static EngineResult deserialize_binary_legacy(
    const char *buffer,
    size_t buffer_length,
    ProjectManifest *out_manifest)
{
    if (buffer_length < PROJECT_MANIFEST_BINARY_SIZE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t offset = sizeof(uint32_t);
    *out_manifest = project_manifest_default();

    memcpy(&out_manifest->engine_version_major, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&out_manifest->engine_version_minor, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&out_manifest->target_fps, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&out_manifest->window_width, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&out_manifest->window_height, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    out_manifest->window.width = out_manifest->window_width;
    out_manifest->window.height = out_manifest->window.height;

    uint32_t dim_val = PROJECT_ZERO_U32;
    memcpy(&dim_val, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    out_manifest->dimension_mode = (ProjectDimensionMode)dim_val;

    memcpy(out_manifest->project_name, buffer + offset, PROJECT_NAME_MAX_LEN);
    offset += PROJECT_NAME_MAX_LEN;
    memcpy(out_manifest->author, buffer + offset, PROJECT_AUTHOR_MAX_LEN);
    offset += PROJECT_AUTHOR_MAX_LEN;
    memcpy(out_manifest->default_scene_uri, buffer + offset, PROJECT_URI_MAX_LEN);
    offset += PROJECT_URI_MAX_LEN;
    memcpy(out_manifest->start_scene, out_manifest->default_scene_uri, PROJECT_URI_MAX_LEN);

    return ENGINE_RESULT_OK;
}

EngineResult project_manifest_deserialize(
    const char *buffer,
    size_t buffer_length,
    ProjectManifest *out_manifest)
{
    if (buffer == NULL || out_manifest == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (buffer_length == PROJECT_ZERO_SZ) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (buffer_length >= sizeof(uint32_t)) {
        uint32_t magic = PROJECT_ZERO_U32;
        memcpy(&magic, buffer, sizeof(uint32_t));
        if (magic == PROJECT_MANIFEST_MAGIC) {
            return deserialize_binary_legacy(buffer, buffer_length, out_manifest);
        }
    }
    return project_manifest_json_parse(buffer, buffer_length, out_manifest);
}
