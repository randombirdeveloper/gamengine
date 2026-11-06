#include "project/project_manifest_json_reader.h"
#include <string.h>
#include "core/core_defs.h"
#include "project/project_defs.h"
#include "project/project_manifest_json_writer.h"

static bool is_whitespace(char c)
{
    return c == PROJECT_CHAR_SPACE || c == PROJECT_CHAR_TAB || c == PROJECT_CHAR_CR || c == PROJECT_CHAR_LF;
}

static size_t skip_ws(const char *buf, size_t len, size_t cursor)
{
    while (cursor < len && is_whitespace(buf[cursor])) {
        cursor += PROJECT_ONE_SZ;
    }
    return cursor;
}

static bool find_json_key(
    const char *buf,
    size_t len,
    const char *key,
    size_t *out_val_start,
    size_t *out_val_len)
{
    if (buf == NULL || key == NULL || out_val_start == NULL || out_val_len == NULL) {
        return false;
    }
    size_t key_len = strlen(key);
    for (size_t i = PROJECT_ZERO_SZ; i + key_len + PROJECT_ONE_SZ < len; i += PROJECT_ONE_SZ) {
        if (buf[i] != PROJECT_CHAR_QUOTE) {
            continue;
        }
        if (strncmp(buf + i + PROJECT_ONE_SZ, key, key_len) != I32_ZERO) {
            continue;
        }
        if (buf[i + PROJECT_ONE_SZ + key_len] != PROJECT_CHAR_QUOTE) {
            continue;
        }
        size_t colon_pos = i + PROJECT_ONE_SZ + key_len + PROJECT_ONE_SZ;
        colon_pos = skip_ws(buf, len, colon_pos);
        if (colon_pos >= len || buf[colon_pos] != PROJECT_CHAR_COLON) {
            continue;
        }
        size_t val_start = skip_ws(buf, len, colon_pos + PROJECT_ONE_SZ);
        if (val_start >= len) {
            return false;
        }
        size_t val_end = val_start;
        if (buf[val_start] == PROJECT_CHAR_QUOTE) {
            val_end += PROJECT_ONE_SZ;
            while (val_end < len && buf[val_end] != PROJECT_CHAR_QUOTE) {
                if (buf[val_end] == PROJECT_CHAR_ESCAPE && val_end + PROJECT_ONE_SZ < len) {
                    val_end += PROJECT_ONE_SZ;
                }
                val_end += PROJECT_ONE_SZ;
            }
            if (val_end < len) {
                val_end += PROJECT_ONE_SZ;
            }
        } else if (buf[val_start] == PROJECT_CHAR_OBJECT_OPEN) {
            size_t depth = PROJECT_ONE_SZ;
            val_end += PROJECT_ONE_SZ;
            while (val_end < len && depth > PROJECT_ZERO_SZ) {
                if (buf[val_end] == PROJECT_CHAR_OBJECT_OPEN) {
                    depth += PROJECT_ONE_SZ;
                } else if (buf[val_end] == PROJECT_CHAR_OBJECT_CLOSE) {
                    depth -= PROJECT_ONE_SZ;
                }
                val_end += PROJECT_ONE_SZ;
            }
        } else {
            while (val_end < len && buf[val_end] != PROJECT_CHAR_COMMA &&
                   buf[val_end] != PROJECT_CHAR_OBJECT_CLOSE && !is_whitespace(buf[val_end])) {
                val_end += PROJECT_ONE_SZ;
            }
        }
        *out_val_start = val_start;
        *out_val_len = val_end - val_start;
        return true;
    }
    return false;
}

static bool parse_str(const char *buf, size_t start, size_t len, char *out_str, size_t cap)
{
    if (len < PROJECT_ONE_SZ + PROJECT_ONE_SZ || buf[start] != PROJECT_CHAR_QUOTE || cap == PROJECT_ZERO_SZ) {
        return false;
    }
    size_t copy_len = len - PROJECT_ONE_SZ - PROJECT_ONE_SZ;
    if (copy_len >= cap) {
        return false;
    }
    memcpy(out_str, buf + start + PROJECT_ONE_SZ, copy_len);
    out_str[copy_len] = CHAR_NULL_TERMINATOR;
    return true;
}

static bool parse_u32(const char *buf, size_t start, size_t len, uint32_t *out_val)
{
    if (len == PROJECT_ZERO_SZ) {
        return false;
    }
    uint32_t val = PROJECT_ZERO_U32;
    for (size_t i = PROJECT_ZERO_SZ; i < len; i += PROJECT_ONE_SZ) {
        char c = buf[start + i];
        if (c < PROJECT_CHAR_DIGIT_ZERO || c > PROJECT_CHAR_DIGIT_NINE) {
            return false;
        }
        val = val * PROJECT_DECIMAL_BASE + (uint32_t)(c - PROJECT_CHAR_DIGIT_ZERO);
    }
    *out_val = val;
    return true;
}

static bool parse_bool(const char *buf, size_t start, size_t len, bool *out_val)
{
    if (len == PROJECT_LEN_TRUE && strncmp(buf + start, PROJECT_STR_TRUE, PROJECT_LEN_TRUE) == I32_ZERO) {
        *out_val = true;
        return true;
    }
    if (len == PROJECT_LEN_FALSE && strncmp(buf + start, PROJECT_STR_FALSE, PROJECT_LEN_FALSE) == I32_ZERO) {
        *out_val = false;
        return true;
    }
    return false;
}

EngineResult project_manifest_json_reader_migrate(
    const char *input_buffer,
    size_t input_length,
    char *out_buffer,
    size_t capacity,
    size_t *out_written)
{
    if (input_buffer == NULL || input_length == PROJECT_ZERO_SZ || out_buffer == NULL || out_written == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ProjectManifest m = project_manifest_default();
    size_t s = PROJECT_ZERO_SZ, l = PROJECT_ZERO_SZ;

    if (find_json_key(input_buffer, input_length, PROJECT_KEY_PROJECT_ID, &s, &l)) {
        parse_str(input_buffer, s, l, m.project_id, sizeof(m.project_id));
    }
    if (find_json_key(input_buffer, input_length, PROJECT_KEY_PROJECT_NAME, &s, &l)) {
        parse_str(input_buffer, s, l, m.project_name, sizeof(m.project_name));
    }
    if (find_json_key(input_buffer, input_length, PROJECT_KEY_GAME_VERSION, &s, &l)) {
        parse_str(input_buffer, s, l, m.game_version, sizeof(m.game_version));
    }
    if (find_json_key(input_buffer, input_length, PROJECT_KEY_REQUIRED_ENGINE_VERSION, &s, &l)) {
        parse_str(input_buffer, s, l, m.required_engine_version, sizeof(m.required_engine_version));
    } else if (find_json_key(input_buffer, input_length, PROJECT_LEGACY_KEY_ENGINE_VERSION, &s, &l)) {
        parse_str(input_buffer, s, l, m.required_engine_version, sizeof(m.required_engine_version));
    }
    if (find_json_key(input_buffer, input_length, PROJECT_KEY_GAME_MODULE, &s, &l)) {
        parse_str(input_buffer, s, l, m.game_module, sizeof(m.game_module));
    }
    if (find_json_key(input_buffer, input_length, PROJECT_KEY_DEFAULT_LOCALE, &s, &l)) {
        parse_str(input_buffer, s, l, m.default_locale, sizeof(m.default_locale));
    }
    if (find_json_key(input_buffer, input_length, PROJECT_KEY_FALLBACK_LOCALE, &s, &l)) {
        parse_str(input_buffer, s, l, m.fallback_locale, sizeof(m.fallback_locale));
    }
    if (find_json_key(input_buffer, input_length, PROJECT_KEY_TARGET_FPS, &s, &l)) {
        parse_u32(input_buffer, s, l, &m.target_fps);
    }
    if (find_json_key(input_buffer, input_length, PROJECT_LEGACY_KEY_WINDOW_WIDTH, &s, &l)) {
        parse_u32(input_buffer, s, l, &m.window.width);
    }
    if (find_json_key(input_buffer, input_length, PROJECT_LEGACY_KEY_WINDOW_HEIGHT, &s, &l)) {
        parse_u32(input_buffer, s, l, &m.window.height);
    }
    if (find_json_key(input_buffer, input_length, PROJECT_KEY_START_SCENE, &s, &l)) {
        parse_str(input_buffer, s, l, m.start_scene, sizeof(m.start_scene));
    }
    if (find_json_key(input_buffer, input_length, PROJECT_KEY_VFS_ROOT, &s, &l)) {
        parse_str(input_buffer, s, l, m.vfs_root, sizeof(m.vfs_root));
    }
    if (find_json_key(input_buffer, input_length, PROJECT_LEGACY_KEY_AUTHOR, &s, &l)) {
        parse_str(input_buffer, s, l, m.author, sizeof(m.author));
    }
    m.schema_version = PROJECT_SCHEMA_VERSION_3;
    m.game_module_abi = PROJECT_REQUIRED_MODULE_ABI_CANONICAL;
    m.save_schema_version = PROJECT_REQUIRED_SAVE_SCHEMA_CANONICAL;
    return project_manifest_json_writer_write(&m, out_buffer, capacity, out_written);
}

EngineResult project_manifest_json_reader_parse(
    const char *buffer,
    size_t length,
    ProjectManifest *out_manifest)
{
    if (buffer == NULL || length == PROJECT_ZERO_SZ || out_manifest == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t s = PROJECT_ZERO_SZ, l = PROJECT_ZERO_SZ;
    uint32_t schema = PROJECT_ZERO_U32;
    if (!find_json_key(buffer, length, PROJECT_KEY_SCHEMA_VERSION, &s, &l) || !parse_u32(buffer, s, l, &schema)) {
        char migrated[PROJECT_MANIFEST_JSON_CAPACITY] = CORE_ZERO_INIT;
        size_t written = PROJECT_ZERO_SZ;
        EngineResult mig_res = project_manifest_json_reader_migrate(buffer, length, migrated, sizeof(migrated), &written);
        if (mig_res != ENGINE_RESULT_OK) {
            return mig_res;
        }
        return project_manifest_json_reader_parse(migrated, written, out_manifest);
    }
    if (schema < PROJECT_SCHEMA_VERSION_3) {
        char migrated[PROJECT_MANIFEST_JSON_CAPACITY] = CORE_ZERO_INIT;
        size_t written = PROJECT_ZERO_SZ;
        EngineResult mig_res = project_manifest_json_reader_migrate(buffer, length, migrated, sizeof(migrated), &written);
        if (mig_res != ENGINE_RESULT_OK) {
            return mig_res;
        }
        return project_manifest_json_reader_parse(migrated, written, out_manifest);
    }
    *out_manifest = project_manifest_default();
    out_manifest->schema_version = schema;

    if (!find_json_key(buffer, length, PROJECT_KEY_PROJECT_ID, &s, &l) || !parse_str(buffer, s, l, out_manifest->project_id, sizeof(out_manifest->project_id))) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!find_json_key(buffer, length, PROJECT_KEY_PROJECT_NAME, &s, &l) || !parse_str(buffer, s, l, out_manifest->project_name, sizeof(out_manifest->project_name))) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!find_json_key(buffer, length, PROJECT_KEY_GAME_VERSION, &s, &l) || !parse_str(buffer, s, l, out_manifest->game_version, sizeof(out_manifest->game_version))) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!find_json_key(buffer, length, PROJECT_KEY_REQUIRED_ENGINE_VERSION, &s, &l) || !parse_str(buffer, s, l, out_manifest->required_engine_version, sizeof(out_manifest->required_engine_version))) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!find_json_key(buffer, length, PROJECT_KEY_GAME_MODULE, &s, &l) || !parse_str(buffer, s, l, out_manifest->game_module, sizeof(out_manifest->game_module))) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!find_json_key(buffer, length, PROJECT_KEY_GAME_MODULE_ABI, &s, &l) || !parse_u32(buffer, s, l, &out_manifest->game_module_abi)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!find_json_key(buffer, length, PROJECT_KEY_DEFAULT_LOCALE, &s, &l) || !parse_str(buffer, s, l, out_manifest->default_locale, sizeof(out_manifest->default_locale))) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!find_json_key(buffer, length, PROJECT_KEY_FALLBACK_LOCALE, &s, &l) || !parse_str(buffer, s, l, out_manifest->fallback_locale, sizeof(out_manifest->fallback_locale))) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!find_json_key(buffer, length, PROJECT_KEY_TARGET_FPS, &s, &l) || !parse_u32(buffer, s, l, &out_manifest->target_fps)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (find_json_key(buffer, length, PROJECT_KEY_WINDOW, &s, &l)) {
        size_t ws = PROJECT_ZERO_SZ, wl = PROJECT_ZERO_SZ;
        if (find_json_key(buffer + s, l, PROJECT_KEY_WIDTH, &ws, &wl)) {
            parse_u32(buffer + s, ws, wl, &out_manifest->window.width);
        }
        if (find_json_key(buffer + s, l, PROJECT_KEY_HEIGHT, &ws, &wl)) {
            parse_u32(buffer + s, ws, wl, &out_manifest->window.height);
        }
        if (find_json_key(buffer + s, l, PROJECT_KEY_FULLSCREEN, &ws, &wl)) {
            parse_bool(buffer + s, ws, wl, &out_manifest->window.fullscreen);
        }
    }
    if (!find_json_key(buffer, length, PROJECT_KEY_START_SCENE, &s, &l) || !parse_str(buffer, s, l, out_manifest->start_scene, sizeof(out_manifest->start_scene))) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!find_json_key(buffer, length, PROJECT_KEY_VFS_ROOT, &s, &l) || !parse_str(buffer, s, l, out_manifest->vfs_root, sizeof(out_manifest->vfs_root))) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!find_json_key(buffer, length, PROJECT_KEY_SAVE_SCHEMA_VERSION, &s, &l) || !parse_u32(buffer, s, l, &out_manifest->save_schema_version)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    out_manifest->window_width = out_manifest->window.width;
    out_manifest->window_height = out_manifest->window.height;
    memcpy(out_manifest->default_scene_uri, out_manifest->start_scene, sizeof(out_manifest->default_scene_uri));
    return project_manifest_validate(out_manifest);
}
