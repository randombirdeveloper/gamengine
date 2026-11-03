#include "assets/asset_manifest.h"
#include <string.h>
#include "config/config_parser.h"
#include "config/config_store.h"
#include "core/hash_fnv1a.h"

typedef struct AssetTypeMapEntry {
    const char *name;
    AssetTypeId type_id;
} AssetTypeMapEntry;

static const AssetTypeMapEntry s_type_map[] = {
    { ASSET_TYPE_NAME_RAW, ASSET_TYPE_RAW_BINARY },
    { ASSET_TYPE_NAME_AUDIO_WAV, ASSET_TYPE_AUDIO_WAV },
    { ASSET_TYPE_NAME_AUDIO_CLIP, ASSET_TYPE_AUDIO_WAV },
    { ASSET_TYPE_NAME_TEXTURE, ASSET_TYPE_TEXTURE },
    { ASSET_TYPE_NAME_SHADER, ASSET_TYPE_SHADER },
    { ASSET_TYPE_NAME_FONT_ATLAS, ASSET_TYPE_FONT_ATLAS },
    { ASSET_TYPE_NAME_SPRITE_ATLAS, ASSET_TYPE_SPRITE_ATLAS },
    { ASSET_TYPE_NAME_TILEMAP, ASSET_TYPE_TILEMAP },
    { ASSET_TYPE_NAME_ANIMATION_CLIP, ASSET_TYPE_ANIMATION_CLIP },
    { ASSET_TYPE_NAME_MESH_3D, ASSET_TYPE_MESH_3D },
    { ASSET_TYPE_NAME_MATERIAL_3D, ASSET_TYPE_MATERIAL_3D },
    { ASSET_TYPE_NAME_CUBEMAP, ASSET_TYPE_CUBEMAP },
    { ASSET_TYPE_NAME_SKELETON, ASSET_TYPE_SKELETON },
    { ASSET_TYPE_NAME_SKINNED_MESH, ASSET_TYPE_SKINNED_MESH },
    { ASSET_TYPE_NAME_SKELETAL_CLIP, ASSET_TYPE_SKELETAL_CLIP }
};

AssetTypeId asset_manifest_resolve_type(StringView type_name)
{
    size_t map_count = sizeof(s_type_map) / sizeof(s_type_map[ASSET_INDEX_FIRST]);
    for (size_t i = ASSET_INDEX_FIRST; i < map_count; i += ASSET_INDEX_STEP) {
        if (string_view_equals(type_name, string_view_from_cstr(s_type_map[i].name))) {
            return s_type_map[i].type_id;
        }
    }
    return hash_fnv1a32_string_view(type_name);
}

ENGINE_NODISCARD EngineResult asset_manifest_create(
    Allocator *allocator,
    size_t initial_capacity,
    AssetManifest *out_manifest)
{
    if (allocator == NULL || out_manifest == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t capacity = (initial_capacity == ASSET_COUNT_ZERO) ? ASSET_DEFAULT_CAPACITY : initial_capacity;
    size_t alloc_size = capacity * sizeof(AssetManifestRecord);
    void *records_mem = NULL;
    EngineResult result = allocator_alloc(allocator, alloc_size, ASSET_ALIGN_RECORD, &records_mem);
    if (result != ENGINE_RESULT_OK) {
        return result;
    }
    memset(records_mem, ASSET_BYTE_ZERO, alloc_size);
    out_manifest->allocator = allocator;
    out_manifest->records = (AssetManifestRecord *)records_mem;
    out_manifest->count = ASSET_COUNT_ZERO;
    out_manifest->capacity = capacity;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_manifest_destroy(AssetManifest *manifest)
{
    if (manifest == NULL || manifest->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (manifest->records != NULL) {
        size_t free_size = manifest->capacity * sizeof(AssetManifestRecord);
        engine_result_ignore(allocator_free(manifest->allocator, manifest->records, free_size));
        manifest->records = NULL;
    }
    manifest->count = ASSET_COUNT_ZERO;
    manifest->capacity = ASSET_COUNT_ZERO;
    manifest->allocator = NULL;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_manifest_add_record(
    AssetManifest *manifest,
    const AssetManifestRecord *record)
{
    if (manifest == NULL || record == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t i = ASSET_INDEX_FIRST; i < manifest->count; i += ASSET_INDEX_STEP) {
        if (manifest->records[i].asset_id == record->asset_id) {
            manifest->records[i] = *record;
            return ENGINE_RESULT_OK;
        }
    }
    if (manifest->count >= manifest->capacity) {
        size_t new_cap = manifest->capacity * ASSET_GROWTH_FACTOR;
        size_t old_size = manifest->capacity * sizeof(AssetManifestRecord);
        size_t new_size = new_cap * sizeof(AssetManifestRecord);
        void *new_records = NULL;
        EngineResult grow_res = allocator_realloc(
            manifest->allocator, manifest->records, old_size, new_size, ASSET_ALIGN_RECORD, &new_records);
        if (grow_res != ENGINE_RESULT_OK) {
            return grow_res;
        }
        manifest->records = (AssetManifestRecord *)new_records;
        manifest->capacity = new_cap;
    }
    manifest->records[manifest->count] = *record;
    manifest->count += ASSET_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_manifest_find_by_id(
    const AssetManifest *manifest,
    AssetId asset_id,
    const AssetManifestRecord **out_record)
{
    if (manifest == NULL || out_record == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t i = ASSET_INDEX_FIRST; i < manifest->count; i += ASSET_INDEX_STEP) {
        if (manifest->records[i].asset_id == asset_id) {
            *out_record = &manifest->records[i];
            return ENGINE_RESULT_OK;
        }
    }
    *out_record = NULL;
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

ENGINE_NODISCARD EngineResult asset_manifest_find_by_name(
    const AssetManifest *manifest,
    StringView logical_name,
    const AssetManifestRecord **out_record)
{
    if (manifest == NULL || out_record == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    AssetId id = hash_fnv1a64_string_view(logical_name);
    return asset_manifest_find_by_id(manifest, id, out_record);
}

static AssetManifestRecord *manifest_get_or_create(AssetManifest *manifest, StringView name)
{
    AssetId id = hash_fnv1a64_string_view(name);
    for (size_t i = ASSET_INDEX_FIRST; i < manifest->count; i += ASSET_INDEX_STEP) {
        if (manifest->records[i].asset_id == id) {
            return &manifest->records[i];
        }
    }
    AssetManifestRecord rec;
    memset(&rec, ASSET_BYTE_ZERO, sizeof(AssetManifestRecord));
    rec.asset_id = id;
    asset_string_copy(rec.logical_name, sizeof(rec.logical_name), name.bytes, name.length_bytes);
    rec.logical_name_length = name.length_bytes;
    if (asset_manifest_add_record(manifest, &rec) != ENGINE_RESULT_OK) {
        return NULL;
    }
    return &manifest->records[manifest->count - ASSET_COUNT_ONE];
}

static void apply_manifest_entry(
    AssetManifest *manifest,
    StringView key_path,
    const ConfigValue *val)
{
    StringView prefix = string_view_from_cstr(ASSET_MANIFEST_SECTION_PREFIX);
    if (!string_view_starts_with(key_path, prefix)) {
        return;
    }
    size_t prefix_len = prefix.length_bytes;
    size_t dot_idx = ASSET_INDEX_FIRST;
    bool found_dot = false;
    for (size_t i = prefix_len; i < key_path.length_bytes; i += ASSET_INDEX_STEP) {
        if (key_path.bytes[i] == ASSET_CHAR_DOT) {
            dot_idx = i;
            found_dot = true;
            break;
        }
    }
    if (!found_dot) {
        return;
    }
    StringView name = {0};
    if (string_view_slice(key_path, prefix_len, dot_idx - prefix_len, &name) != ENGINE_RESULT_OK) {
        return;
    }
    StringView prop = {0};
    size_t prop_offset = dot_idx + ASSET_INDEX_STEP;
    if (string_view_slice(key_path, prop_offset, key_path.length_bytes - prop_offset, &prop) != ENGINE_RESULT_OK) {
        return;
    }
    AssetManifestRecord *record = manifest_get_or_create(manifest, name);
    if (record == NULL) {
        return;
    }
    if (string_view_equals(prop, string_view_from_cstr(ASSET_FIELD_TYPE)) && val->type == CONFIG_VALUE_TYPE_STRING) {
        record->asset_type = asset_manifest_resolve_type(val->string_val);
        asset_string_copy(record->type_name, sizeof(record->type_name),
            val->string_val.bytes, val->string_val.length_bytes);
        record->type_name_length = val->string_val.length_bytes;
    } else if (string_view_equals(prop, string_view_from_cstr(ASSET_FIELD_URI)) && val->type == CONFIG_VALUE_TYPE_STRING) {
        asset_string_copy(record->uri, sizeof(record->uri),
            val->string_val.bytes, val->string_val.length_bytes);
        record->uri_length = val->string_val.length_bytes;
    } else if (string_view_equals(prop, string_view_from_cstr(ASSET_FIELD_DEPENDENCIES)) && val->type == CONFIG_VALUE_TYPE_ARRAY) {
        for (size_t d = ASSET_INDEX_FIRST; d < val->array_count && d < ASSET_MAX_DEPENDENCIES; d += ASSET_INDEX_STEP) {
            const ConfigValue *elem = &val->array_elems[d];
            if (elem->type == CONFIG_VALUE_TYPE_STRING) {
                record->dependencies[record->dependency_count] = hash_fnv1a64_string_view(elem->string_val);
                record->dependency_count += ASSET_COUNT_ONE;
            }
        }
    }
}

ENGINE_NODISCARD EngineResult asset_manifest_parse_text(
    Allocator *scratch_allocator,
    StringView text,
    AssetManifest *out_manifest)
{
    if (scratch_allocator == NULL || out_manifest == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ConfigStore *store = NULL;
    EngineResult res = config_store_create(scratch_allocator, &store);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = config_parser_parse_text(store, text);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(config_store_destroy(store));
        return res;
    }
    size_t count = config_store_entry_count(store);
    for (size_t i = ASSET_INDEX_FIRST; i < count; i += ASSET_INDEX_STEP) {
        StringView key_path = {0};
        const ConfigValue *val = NULL;
        if (config_store_entry_at(store, i, &key_path, &val) == ENGINE_RESULT_OK && val != NULL) {
            apply_manifest_entry(out_manifest, key_path, val);
        }
    }
    engine_result_ignore(config_store_destroy(store));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_manifest_load_vfs(
    Allocator *scratch_allocator,
    const VfsContext *vfs,
    StringView uri,
    AssetManifest *out_manifest)
{
    if (scratch_allocator == NULL || vfs == NULL || out_manifest == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint8_t *bytes = NULL;
    size_t size = ASSET_COUNT_ZERO;
    EngineResult res = vfs_context_read_entire_file(vfs, uri, scratch_allocator, &bytes, &size);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    StringView view = string_view_from_parts((const char *)bytes, size);
    res = asset_manifest_parse_text(scratch_allocator, view, out_manifest);
    engine_result_ignore(allocator_free(scratch_allocator, bytes, size));
    return res;
}
