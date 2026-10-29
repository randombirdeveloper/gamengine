#include "assets/asset_registry.h"
#include <string.h>
#include "core/hash_fnv1a.h"

ENGINE_NODISCARD EngineResult asset_registry_create(
    Allocator *allocator,
    const VfsContext *vfs,
    const AssetManifest *manifest,
    size_t initial_slot_capacity,
    AssetRegistry *out_registry)
{
    if (allocator == NULL || vfs == NULL || manifest == NULL || out_registry == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t cap = (initial_slot_capacity == ASSET_COUNT_ZERO) ? ASSET_DEFAULT_CAPACITY : initial_slot_capacity;
    size_t alloc_size = cap * sizeof(AssetSlot);
    void *slots_mem = NULL;
    EngineResult result = allocator_alloc(allocator, alloc_size, ASSET_ALIGN_SLOT, &slots_mem);
    if (result != ENGINE_RESULT_OK) {
        return result;
    }
    memset(slots_mem, ASSET_BYTE_ZERO, alloc_size);
    *out_registry = (AssetRegistry){
        .allocator = allocator, .vfs = vfs, .manifest = manifest,
        .slots = (AssetSlot *)slots_mem, .slot_count = ASSET_COUNT_ZERO,
        .slot_capacity = cap
    };
    asset_loader_table_init(&out_registry->loader_table);
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_registry_register_loader(
    AssetRegistry *registry,
    const AssetLoaderVTable *loader)
{
    if (registry == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    return asset_loader_table_register(&registry->loader_table, loader);
}

ENGINE_NODISCARD EngineResult asset_registry_find_loader(
    const AssetRegistry *registry,
    AssetTypeId asset_type,
    const AssetLoaderVTable **out_loader)
{
    if (registry == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    return asset_loader_table_find(&registry->loader_table, asset_type, out_loader);
}

static void registry_unload_slot(AssetRegistry *registry, AssetSlot *slot)
{
    if (slot->state == ASSET_STATE_READY && slot->asset_data != NULL) {
        asset_loader_table_unload_resource(
            &registry->loader_table, registry->allocator, slot->asset_type, slot->asset_data);
        slot->asset_data = NULL;
        slot->state = ASSET_STATE_UNLOADED;
    }
}

ENGINE_NODISCARD EngineResult asset_registry_destroy(AssetRegistry *registry)
{
    if (registry == NULL || registry->allocator == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    for (size_t i = ASSET_INDEX_FIRST; i < registry->slot_count; i += ASSET_INDEX_STEP) {
        registry_unload_slot(registry, &registry->slots[i]);
    }
    if (registry->slots != NULL) {
        engine_result_ignore(allocator_free(registry->allocator, registry->slots, registry->slot_capacity * sizeof(AssetSlot)));
    }
    memset(registry, ASSET_BYTE_ZERO, sizeof(AssetRegistry));
    return ENGINE_RESULT_OK;
}

static EngineResult registry_read_and_load(
    AssetRegistry *registry,
    const AssetSlot *slot,
    void **out_data,
    const AssetLoaderVTable **out_loader)
{
    const AssetLoaderVTable *loader = NULL;
    EngineResult res = asset_loader_table_find(&registry->loader_table, slot->asset_type, &loader);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    StringView uri_view = string_view_from_parts(slot->uri, slot->uri_length);
    uint8_t *bytes = NULL;
    size_t size = ASSET_COUNT_ZERO;
    res = vfs_context_read_entire_file(registry->vfs, uri_view, registry->allocator, &bytes, &size);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = loader->load_from_bytes(registry->allocator, bytes, size, out_data);
    engine_result_ignore(allocator_free(registry->allocator, bytes, size));
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    *out_loader = loader;
    return ENGINE_RESULT_OK;
}

static EngineResult registry_find_or_create_slot(
    AssetRegistry *registry,
    AssetId asset_id,
    size_t *out_slot_index)
{
    for (size_t i = ASSET_INDEX_FIRST; i < registry->slot_count; i += ASSET_INDEX_STEP) {
        if (registry->slots[i].asset_id == asset_id) {
            *out_slot_index = i;
            return ENGINE_RESULT_OK;
        }
    }
    const AssetManifestRecord *rec = NULL;
    EngineResult find_res = asset_manifest_find_by_id(registry->manifest, asset_id, &rec);
    if (find_res != ENGINE_RESULT_OK) {
        return find_res;
    }
    if (registry->slot_count >= registry->slot_capacity) {
        size_t new_cap = registry->slot_capacity * ASSET_GROWTH_FACTOR;
        void *new_slots = NULL;
        EngineResult grow_res = allocator_realloc(
            registry->allocator, registry->slots, registry->slot_capacity * sizeof(AssetSlot),
            new_cap * sizeof(AssetSlot), ASSET_ALIGN_SLOT, &new_slots);
        if (grow_res != ENGINE_RESULT_OK) {
            return grow_res;
        }
        registry->slots = (AssetSlot *)new_slots;
        registry->slot_capacity = new_cap;
    }
    size_t idx = registry->slot_count;
    AssetSlot *slot = &registry->slots[idx];
    *slot = (AssetSlot){
        .asset_id = rec->asset_id, .logical_name_length = rec->logical_name_length,
        .uri_length = rec->uri_length, .asset_type = rec->asset_type,
        .generation = ASSET_INITIAL_GENERATION, .ref_count = ASSET_REF_COUNT_ZERO,
        .state = ASSET_STATE_UNLOADED, .asset_data = NULL
    };
    asset_string_copy(slot->logical_name, sizeof(slot->logical_name), rec->logical_name, rec->logical_name_length);
    asset_string_copy(slot->uri, sizeof(slot->uri), rec->uri, rec->uri_length);
    registry->slot_count += ASSET_COUNT_ONE;
    *out_slot_index = idx;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_registry_acquire_by_id(
    AssetRegistry *registry,
    AssetId asset_id,
    AssetHandle *out_handle)
{
    if (registry == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t idx = ASSET_INDEX_FIRST;
    EngineResult res = registry_find_or_create_slot(registry, asset_id, &idx);
    if (res != ENGINE_RESULT_OK) {
        *out_handle = ASSET_HANDLE_INVALID;
        return res;
    }
    AssetSlot *slot = &registry->slots[idx];
    if (slot->state != ASSET_STATE_READY) {
        const AssetLoaderVTable *loader = NULL;
        res = registry_read_and_load(registry, slot, &slot->asset_data, &loader);
        slot->state = (res == ENGINE_RESULT_OK) ? ASSET_STATE_READY : ASSET_STATE_FAILED;
        if (res != ENGINE_RESULT_OK) {
            *out_handle = ASSET_HANDLE_INVALID;
            return res;
        }
    }
    slot->ref_count += ASSET_COUNT_ONE;
    out_handle->slot_index = (uint32_t)idx;
    out_handle->generation = slot->generation;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_registry_acquire_by_name(
    AssetRegistry *registry,
    StringView logical_name,
    AssetHandle *out_handle)
{
    if (registry == NULL || out_handle == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    return asset_registry_acquire_by_id(registry, hash_fnv1a64_string_view(logical_name), out_handle);
}

static EngineResult get_valid_slot(const AssetRegistry *reg, AssetHandle h, const AssetSlot **out_slot)
{
    if (reg == NULL || out_slot == NULL || !asset_handle_is_valid(h) || h.slot_index >= reg->slot_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (reg->slots[h.slot_index].generation != h.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    *out_slot = &reg->slots[h.slot_index];
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_registry_release(AssetRegistry *registry, AssetHandle handle)
{
    const AssetSlot *const_slot = NULL;
    EngineResult res = get_valid_slot(registry, handle, &const_slot);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    AssetSlot *slot = &registry->slots[handle.slot_index];
    if (slot->ref_count == ASSET_REF_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    slot->ref_count -= ASSET_COUNT_ONE;
    if (slot->ref_count == ASSET_REF_COUNT_ZERO) {
        registry_unload_slot(registry, slot);
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_registry_get_data(
    const AssetRegistry *registry,
    AssetHandle handle,
    void **out_asset_data)
{
    if (out_asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const AssetSlot *slot = NULL;
    EngineResult res = get_valid_slot(registry, handle, &slot);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    if (slot->state != ASSET_STATE_READY || slot->asset_data == NULL) {
        *out_asset_data = NULL;
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_asset_data = slot->asset_data;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_registry_get_state(
    const AssetRegistry *registry,
    AssetHandle handle,
    AssetLoadState *out_state)
{
    if (out_state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const AssetSlot *slot = NULL;
    EngineResult res = get_valid_slot(registry, handle, &slot);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    *out_state = slot->state;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_registry_reload(AssetRegistry *registry, AssetHandle handle)
{
    const AssetSlot *const_slot = NULL;
    EngineResult res = get_valid_slot(registry, handle, &const_slot);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    AssetSlot *slot = &registry->slots[handle.slot_index];
    const AssetLoaderVTable *loader = NULL;
    void *new_data = NULL;
    res = registry_read_and_load(registry, slot, &new_data, &loader);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    if (slot->asset_data != NULL) {
        engine_result_ignore(loader->unload_resource(registry->allocator, slot->asset_data));
    }
    slot->asset_data = new_data;
    slot->state = ASSET_STATE_READY;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_registry_reload_by_id(AssetRegistry *registry, AssetId asset_id)
{
    if (registry == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    for (size_t i = ASSET_INDEX_FIRST; i < registry->slot_count; i += ASSET_INDEX_STEP) {
        if (registry->slots[i].asset_id == asset_id) {
            AssetHandle handle = { .slot_index = (uint32_t)i, .generation = registry->slots[i].generation };
            return asset_registry_reload(registry, handle);
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

size_t asset_registry_active_count(const AssetRegistry *registry)
{
    if (registry == NULL) {
        return ASSET_COUNT_ZERO;
    }
    size_t active = ASSET_COUNT_ZERO;
    for (size_t i = ASSET_INDEX_FIRST; i < registry->slot_count; i += ASSET_INDEX_STEP) {
        if (registry->slots[i].state == ASSET_STATE_READY && registry->slots[i].ref_count > ASSET_REF_COUNT_ZERO) {
            active += ASSET_COUNT_ONE;
        }
    }
    return active;
}
