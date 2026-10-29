#include "project/project_manifest.h"
#include <string.h>

ProjectManifest project_manifest_default(void)
{
    ProjectManifest m = {0};
    memcpy(m.project_name, PROJECT_DEFAULT_NAME, sizeof(PROJECT_DEFAULT_NAME));
    memcpy(m.author, PROJECT_DEFAULT_AUTHOR, sizeof(PROJECT_DEFAULT_AUTHOR));
    memcpy(m.default_scene_uri, PROJECT_DEFAULT_SCENE, sizeof(PROJECT_DEFAULT_SCENE));
    m.engine_version_major = PROJECT_VERSION_MAJOR;
    m.engine_version_minor = PROJECT_VERSION_MINOR;
    m.target_fps = PROJECT_DEFAULT_FPS;
    m.window_width = PROJECT_DEFAULT_WIDTH;
    m.window_height = PROJECT_DEFAULT_HEIGHT;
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

EngineResult project_manifest_serialize(
    const ProjectManifest *manifest,
    char *out_buffer,
    size_t buffer_capacity,
    size_t *out_written_bytes)
{
    if (manifest == NULL || out_buffer == NULL || out_written_bytes == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (buffer_capacity < PROJECT_MANIFEST_BINARY_SIZE) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    size_t offset = PROJECT_ZERO_SZ;

    uint32_t magic = PROJECT_MANIFEST_MAGIC;
    memcpy(out_buffer + offset, &magic, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(out_buffer + offset, &manifest->engine_version_major, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(out_buffer + offset, &manifest->engine_version_minor, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(out_buffer + offset, &manifest->target_fps, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(out_buffer + offset, &manifest->window_width, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(out_buffer + offset, &manifest->window_height, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    uint32_t dim_val = (uint32_t)manifest->dimension_mode;
    memcpy(out_buffer + offset, &dim_val, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(out_buffer + offset, manifest->project_name, PROJECT_NAME_MAX_LEN);
    offset += PROJECT_NAME_MAX_LEN;

    memcpy(out_buffer + offset, manifest->author, PROJECT_AUTHOR_MAX_LEN);
    offset += PROJECT_AUTHOR_MAX_LEN;

    memcpy(out_buffer + offset, manifest->default_scene_uri, PROJECT_URI_MAX_LEN);
    offset += PROJECT_URI_MAX_LEN;

    *out_written_bytes = offset;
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
    if (buffer_length < PROJECT_MANIFEST_BINARY_SIZE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t offset = PROJECT_ZERO_SZ;

    uint32_t magic = PROJECT_ZERO_U32;
    memcpy(&magic, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    if (magic != PROJECT_MANIFEST_MAGIC) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    memset(out_manifest, (int)PROJECT_ZERO_U32, sizeof(ProjectManifest));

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

    return ENGINE_RESULT_OK;
}
