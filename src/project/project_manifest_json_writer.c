#include "project/project_manifest_json_writer.h"
#include <string.h>
#include "core/core_defs.h"
#include "project/project_defs.h"

static size_t append_raw(char *buf, size_t cap, size_t offset, const char *text, bool *out_overflow)
{
    if (*out_overflow) {
        return offset;
    }
    size_t len = strlen(text);
    if (offset + len >= cap) {
        *out_overflow = true;
        return offset;
    }
    memcpy(buf + offset, text, len);
    offset += len;
    buf[offset] = CHAR_NULL_TERMINATOR;
    return offset;
}

static size_t append_u32_val(char *buf, size_t cap, size_t offset, uint32_t val, bool *out_overflow)
{
    if (*out_overflow) {
        return offset;
    }
    char temp[PROJECT_TEMP_NUM_BUF_CAP] = CORE_ZERO_INIT;
    size_t pos = PROJECT_ZERO_SZ;
    if (val == PROJECT_ZERO_U32) {
        temp[pos] = PROJECT_CHAR_DIGIT_ZERO;
        pos += PROJECT_ONE_SZ;
    } else {
        char rev[PROJECT_TEMP_NUM_BUF_CAP] = CORE_ZERO_INIT;
        size_t rev_pos = PROJECT_ZERO_SZ;
        while (val > PROJECT_ZERO_U32) {
            rev[rev_pos] = (char)(PROJECT_CHAR_DIGIT_ZERO + (val % PROJECT_DECIMAL_BASE));
            rev_pos += PROJECT_ONE_SZ;
            val /= PROJECT_DECIMAL_BASE;
        }
        while (rev_pos > PROJECT_ZERO_SZ) {
            rev_pos -= PROJECT_ONE_SZ;
            temp[pos] = rev[rev_pos];
            pos += PROJECT_ONE_SZ;
        }
    }
    temp[pos] = CHAR_NULL_TERMINATOR;
    return append_raw(buf, cap, offset, temp, out_overflow);
}

EngineResult project_manifest_json_writer_write(
    const ProjectManifest *manifest,
    char *out_buffer,
    size_t capacity,
    size_t *out_written)
{
    if (manifest == NULL || out_buffer == NULL || out_written == NULL || capacity == PROJECT_ZERO_SZ) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    bool overflow = false;
    size_t off = PROJECT_ZERO_SZ;
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_SCHEMA, &overflow);
    off = append_u32_val(out_buffer, capacity, off, manifest->schema_version, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_PROJECT_ID, &overflow);
    off = append_raw(out_buffer, capacity, off, manifest->project_id, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_PROJECT_NAME, &overflow);
    off = append_raw(out_buffer, capacity, off, manifest->project_name, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_GAME_VERSION, &overflow);
    off = append_raw(out_buffer, capacity, off, manifest->game_version, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_REQ_ENGINE, &overflow);
    off = append_raw(out_buffer, capacity, off, manifest->required_engine_version, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_GAME_MODULE, &overflow);
    off = append_raw(out_buffer, capacity, off, manifest->game_module, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_GAME_ABI, &overflow);
    off = append_u32_val(out_buffer, capacity, off, manifest->game_module_abi, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_DEF_LOCALE, &overflow);
    off = append_raw(out_buffer, capacity, off, manifest->default_locale, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_FALLBACK_LOCALE, &overflow);
    off = append_raw(out_buffer, capacity, off, manifest->fallback_locale, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_TARGET_FPS, &overflow);
    off = append_u32_val(out_buffer, capacity, off, manifest->target_fps, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_WINDOW, &overflow);
    off = append_u32_val(out_buffer, capacity, off, manifest->window.width, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_HEIGHT, &overflow);
    off = append_u32_val(out_buffer, capacity, off, manifest->window.height, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_FULLSCREEN, &overflow);
    off = append_raw(out_buffer, capacity, off, manifest->window.fullscreen ? PROJECT_STR_TRUE : PROJECT_STR_FALSE, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_START_SCENE, &overflow);
    off = append_raw(out_buffer, capacity, off, manifest->start_scene, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_VFS_ROOT, &overflow);
    off = append_raw(out_buffer, capacity, off, manifest->vfs_root, &overflow);
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_PREFIX_SAVE_SCHEMA, &overflow);
    off = append_u32_val(out_buffer, capacity, off, manifest->save_schema_version, &overflow);
    if (manifest->extra_json_length > PROJECT_ZERO_SZ) {
        off = append_raw(out_buffer, capacity, off, manifest->extra_json, &overflow);
    }
    off = append_raw(out_buffer, capacity, off, PROJECT_JSON_SUFFIX, &overflow);
    if (overflow) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    *out_written = off;
    return ENGINE_RESULT_OK;
}
