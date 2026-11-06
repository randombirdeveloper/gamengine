#include "scene/scene_migration_registry.h"
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"
#include "scene/scene_json_reader.h"
#include "scene/scene_migration_registry_defs.h"

EngineResult scene_migration_detect_version(
    const char *json_text,
    size_t length,
    uint32_t *out_version)
{
    if (json_text == NULL || length == SIZE_ZERO || out_version == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SceneJsonSlice root = {json_text, length};
    SceneJsonSlice val = {0};
    if (scene_json_find_value(root, SCENE_KEY_SCHEMA_VERSION, &val)) {
        uint32_t v = U32_ZERO;
        if (scene_json_parse_u32(val, &v) == ENGINE_RESULT_OK && v != U32_ZERO) {
            *out_version = v;
            return ENGINE_RESULT_OK;
        }
    }
    *out_version = SCENE_SCHEMA_VERSION_1;
    return ENGINE_RESULT_OK;
}

static bool is_whitespace(char c)
{
    return c == SCENE_MIGRATION_CHAR_SPACE || c == SCENE_MIGRATION_CHAR_LF ||
        c == SCENE_MIGRATION_CHAR_CR || c == SCENE_MIGRATION_CHAR_TAB;
}

EngineResult scene_migration_upgrade(
    const char *input_json,
    size_t input_len,
    Allocator *allocator,
    char **out_json,
    size_t *out_len)
{
    if (input_json == NULL || input_len == SIZE_ZERO || allocator == NULL ||
        out_json == NULL || out_len == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_json = NULL;
    *out_len = SIZE_ZERO;

    uint32_t ver = SCENE_SCHEMA_VERSION_1;
    EngineResult res = scene_migration_detect_version(input_json, input_len, &ver);
    if (res != ENGINE_RESULT_OK) { return res; }

    if (ver == SCENE_SCHEMA_VERSION_3) {
        char *buf = NULL;
        res = allocator_alloc(allocator, input_len + SIZE_ONE, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&buf);
        if (res != ENGINE_RESULT_OK || buf == NULL) { return ENGINE_RESULT_ERR_OUT_OF_MEMORY; }
        memcpy(buf, input_json, input_len);
        buf[input_len] = CHAR_NULL_TERMINATOR;
        *out_json = buf;
        *out_len = input_len;
        return ENGINE_RESULT_OK;
    }

    SceneJsonSlice root = {input_json, input_len};
    SceneJsonSlice entities = {0};
    bool has_entities = scene_json_find_array(root, SCENE_KEY_ENTITIES, &entities);
    if (!has_entities) {
        has_entities = scene_json_find_array(root, SCENE_KEY_ENTITIES_LOWER, &entities);
    }

    const char *ent_text = SCENE_MIGRATION_EMPTY_ARRAY;
    size_t ent_len = SCENE_MIGRATION_EMPTY_ARRAY_LEN;
    if (has_entities && entities.length > SIZE_ZERO) {
        ent_text = entities.data;
        ent_len = entities.length;
    } else {
        size_t trimmed_start = INDEX_FIRST;
        while (trimmed_start < input_len && is_whitespace(input_json[trimmed_start])) {
            trimmed_start += INDEX_STEP;
        }
        if (trimmed_start < input_len && input_json[trimmed_start] == SCENE_MIGRATION_CHAR_BRACKET_OPEN) {
            size_t trimmed_end = input_len;
            while (trimmed_end > trimmed_start && is_whitespace(input_json[trimmed_end - INDEX_STEP])) {
                trimmed_end -= INDEX_STEP;
            }
            ent_text = input_json + trimmed_start;
            ent_len = trimmed_end - trimmed_start;
        }
    }

    const char *scene_id = SCENE_DEFAULT_SCENE_ID;
    char id_buf[SCENE_MIGRATION_ID_BUF_CAP] = {0};
    SceneJsonSlice id_val = {0};
    if (scene_json_find_value(root, SCENE_KEY_SCENE_ID, &id_val) && id_val.length > SIZE_ZERO &&
        id_val.length < sizeof(id_buf)) {
        size_t s = INDEX_FIRST, l = id_val.length;
        if (id_val.data[INDEX_FIRST] == SCENE_MIGRATION_CHAR_QUOTE &&
            id_val.data[l - INDEX_STEP] == SCENE_MIGRATION_CHAR_QUOTE &&
            l >= SCENE_MIGRATION_QUOTE_LEN) {
            s = INDEX_STEP;
            l -= SCENE_MIGRATION_QUOTE_LEN;
        }
        if (l > SIZE_ZERO && l < sizeof(id_buf)) {
            memcpy(id_buf, id_val.data + s, l);
            id_buf[l] = CHAR_NULL_TERMINATOR;
            scene_id = id_buf;
        }
    }

    size_t l_pfx1 = strlen(SCENE_MIGRATION_PFX_HEADER);
    size_t l_id = strlen(scene_id);
    size_t l_pfx2 = strlen(SCENE_MIGRATION_PFX_ENTITIES);
    size_t l_sfx = strlen(SCENE_MIGRATION_SFX_CLOSE);
    size_t exact_len = l_pfx1 + l_id + l_pfx2 + ent_len + l_sfx;

    char *buf = NULL;
    res = allocator_alloc(allocator, exact_len + SIZE_ONE, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&buf);
    if (res != ENGINE_RESULT_OK || buf == NULL) { return ENGINE_RESULT_ERR_OUT_OF_MEMORY; }

    size_t off = INDEX_FIRST;
    memcpy(buf + off, SCENE_MIGRATION_PFX_HEADER, l_pfx1);
    off += l_pfx1;

    memcpy(buf + off, scene_id, l_id);
    off += l_id;

    memcpy(buf + off, SCENE_MIGRATION_PFX_ENTITIES, l_pfx2);
    off += l_pfx2;

    memcpy(buf + off, ent_text, ent_len);
    off += ent_len;

    memcpy(buf + off, SCENE_MIGRATION_SFX_CLOSE, l_sfx);
    off += l_sfx;

    buf[off] = CHAR_NULL_TERMINATOR;
    *out_json = buf;
    *out_len = off;
    return ENGINE_RESULT_OK;
}
