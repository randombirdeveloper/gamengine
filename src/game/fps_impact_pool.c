#include "game/fps_impact_pool.h"
#include <string.h>
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "config/config_store.h"
#include "core/core_defs.h"
#include "game/fps_decal_geometry.h"
#include "game/fps_surface_query.h"

EngineResult fps_decal_config_load(Allocator *allocator, VfsContext *vfs, FpsDecalConfig *out_config)
{
    if (allocator == NULL || vfs == NULL || out_config == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    ConfigStore *store = NULL;
    EngineResult status = config_store_create(allocator, &store);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = config_parser_load_vfs(store, vfs, string_view_from_cstr(FPS_DECAL_CONFIG_URI), allocator);
    static const ConfigFieldSchema schema[] = {
        {FPS_DECAL_KEY_CAPACITY, CONFIG_VALUE_TYPE_INT64, true, FPS_DECAL_MIN_CAPACITY, FPS_DECAL_MAX_CAPACITY},
        {FPS_DECAL_KEY_LIFETIME, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_DECAL_MIN_LIFETIME, FPS_DECAL_MAX_LIFETIME},
        {FPS_DECAL_KEY_FADE, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_DECAL_MIN_FADE, FPS_DECAL_MAX_FADE},
        {FPS_DECAL_KEY_OFFSET, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_DECAL_MIN_OFFSET, FPS_DECAL_MAX_OFFSET},
        {FPS_DECAL_KEY_SIZE_CONCRETE, CONFIG_VALUE_TYPE_FLOAT64, false, FPS_DECAL_MIN_SIZE, FPS_DECAL_MAX_SIZE},
        {FPS_DECAL_KEY_SIZE_METAL, CONFIG_VALUE_TYPE_FLOAT64, false, FPS_DECAL_MIN_SIZE, FPS_DECAL_MAX_SIZE},
        {FPS_DECAL_KEY_SIZE_WOOD, CONFIG_VALUE_TYPE_FLOAT64, false, FPS_DECAL_MIN_SIZE, FPS_DECAL_MAX_SIZE},
        {FPS_DECAL_KEY_SIZE_FLESH, CONFIG_VALUE_TYPE_FLOAT64, false, FPS_DECAL_MIN_SIZE, FPS_DECAL_MAX_SIZE}
    };
    if (status == ENGINE_RESULT_OK) { status = config_schema_validate_section(store, schema, FPS_DECAL_SCHEMA_COUNT); }
    FpsDecalConfig cfg = {
        FPS_DECAL_DEFAULT_CAPACITY, FPS_DECAL_DEFAULT_LIFETIME, FPS_DECAL_DEFAULT_FADE, FPS_DECAL_DEFAULT_OFFSET,
        FPS_DECAL_SIZE_CONCRETE, FPS_DECAL_SIZE_METAL, FPS_DECAL_SIZE_WOOD, FPS_DECAL_SIZE_FLESH
    };
    int64_t cap_val = I32_ZERO;
    double dbl_val = DOUBLE_ZERO;
    if (status == ENGINE_RESULT_OK) {
        if (config_store_get_int64(store, string_view_from_cstr(FPS_DECAL_KEY_CAPACITY), &cap_val) == ENGINE_RESULT_OK) { cfg.capacity = (size_t)cap_val; }
        if (config_store_get_float64(store, string_view_from_cstr(FPS_DECAL_KEY_LIFETIME), &dbl_val) == ENGINE_RESULT_OK) { cfg.default_lifetime = (float)dbl_val; }
        if (config_store_get_float64(store, string_view_from_cstr(FPS_DECAL_KEY_FADE), &dbl_val) == ENGINE_RESULT_OK) { cfg.fade_duration = (float)dbl_val; }
        if (config_store_get_float64(store, string_view_from_cstr(FPS_DECAL_KEY_OFFSET), &dbl_val) == ENGINE_RESULT_OK) { cfg.normal_offset = (float)dbl_val; }
        if (config_store_get_float64(store, string_view_from_cstr(FPS_DECAL_KEY_SIZE_CONCRETE), &dbl_val) == ENGINE_RESULT_OK) { cfg.size_concrete = (float)dbl_val; }
        if (config_store_get_float64(store, string_view_from_cstr(FPS_DECAL_KEY_SIZE_METAL), &dbl_val) == ENGINE_RESULT_OK) { cfg.size_metal = (float)dbl_val; }
        if (config_store_get_float64(store, string_view_from_cstr(FPS_DECAL_KEY_SIZE_WOOD), &dbl_val) == ENGINE_RESULT_OK) { cfg.size_wood = (float)dbl_val; }
        if (config_store_get_float64(store, string_view_from_cstr(FPS_DECAL_KEY_SIZE_FLESH), &dbl_val) == ENGINE_RESULT_OK) { cfg.size_flesh = (float)dbl_val; }
    }
    engine_result_ignore(config_store_destroy(store));
    if (status == ENGINE_RESULT_OK) { *out_config = cfg; }
    return status;
}

EngineResult fps_impact_pool_init(FpsImpactPool *pool, Allocator *allocator, const FpsDecalConfig *config)
{
    if (pool == NULL || allocator == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    size_t cap = (config != NULL) ? config->capacity : (size_t)FPS_DECAL_DEFAULT_CAPACITY;
    if (cap < (size_t)FPS_DECAL_MIN_CAPACITY || cap > (size_t)FPS_DECAL_MAX_CAPACITY) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    size_t bytes = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(cap, sizeof(FpsDecalEntry), &bytes);
    if (status != ENGINE_RESULT_OK) { return status; }
    FpsDecalEntry *entries = NULL;
    status = allocator_alloc_zeroed(allocator, bytes, _Alignof(FpsDecalEntry), (void **)&entries);
    if (status != ENGINE_RESULT_OK) { return status; }
    pool->allocator = allocator;
    pool->entries = entries;
    pool->capacity = cap;
    pool->active_count = SIZE_ZERO;
    pool->sequence_counter = U64_ZERO;
    pool->default_lifetime = config != NULL && config->default_lifetime > FPS_F32_ZERO ? config->default_lifetime : FPS_DECAL_DEFAULT_LIFETIME;
    pool->fade_duration = config != NULL && config->fade_duration >= FPS_F32_ZERO ? config->fade_duration : FPS_DECAL_DEFAULT_FADE;
    pool->normal_offset = config != NULL && config->normal_offset > FPS_F32_ZERO ? config->normal_offset : FPS_DECAL_DEFAULT_OFFSET;
    pool->size_concrete = config != NULL && config->size_concrete > FPS_F32_ZERO ? config->size_concrete : FPS_DECAL_SIZE_CONCRETE;
    pool->size_metal = config != NULL && config->size_metal > FPS_F32_ZERO ? config->size_metal : FPS_DECAL_SIZE_METAL;
    pool->size_wood = config != NULL && config->size_wood > FPS_F32_ZERO ? config->size_wood : FPS_DECAL_SIZE_WOOD;
    pool->size_flesh = config != NULL && config->size_flesh > FPS_F32_ZERO ? config->size_flesh : FPS_DECAL_SIZE_FLESH;
    return ENGINE_RESULT_OK;
}

EngineResult fps_impact_pool_destroy(FpsImpactPool *pool)
{
    if (pool == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (pool->allocator != NULL && pool->entries != NULL) {
        size_t bytes = pool->capacity * sizeof(FpsDecalEntry);
        engine_result_ignore(allocator_free(pool->allocator, pool->entries, bytes));
    }
    memset(pool, BYTE_ZERO, sizeof(*pool));
    return ENGINE_RESULT_OK;
}

EngineResult fps_impact_pool_reset(FpsImpactPool *pool)
{
    if (pool == NULL || pool->entries == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memset(pool->entries, BYTE_ZERO, pool->capacity * sizeof(FpsDecalEntry));
    pool->active_count = SIZE_ZERO;
    pool->sequence_counter = U64_ZERO;
    return ENGINE_RESULT_OK;
}

static size_t select_slot(FpsImpactPool *pool)
{
    for (size_t i = SIZE_ZERO; i < pool->capacity; i += SIZE_ONE) {
        if (!pool->entries[i].is_active) {
            pool->active_count += SIZE_ONE;
            return i;
        }
    }
    size_t oldest_index = SIZE_ZERO;
    uint64_t oldest_seq = UINT64_MAX;
    for (size_t i = SIZE_ZERO; i < pool->capacity; i += SIZE_ONE) {
        if (pool->entries[i].sequence < oldest_seq) {
            oldest_seq = pool->entries[i].sequence;
            oldest_index = i;
        }
    }
    return oldest_index;
}

static void select_material_profile(const FpsImpactPool *pool, uint32_t material, float *out_size, uint32_t *out_color)
{
    switch ((FpsSurfaceMaterial)material) {
        case FPS_MATERIAL_METAL:
            *out_size = pool->size_metal;
            *out_color = FPS_DECAL_COLOR_METAL;
            break;
        case FPS_MATERIAL_WOOD:
            *out_size = pool->size_wood;
            *out_color = FPS_DECAL_COLOR_WOOD;
            break;
        case FPS_MATERIAL_FLESH:
            *out_size = pool->size_flesh;
            *out_color = FPS_DECAL_COLOR_FLESH;
            break;
        case FPS_MATERIAL_CONCRETE:
        default:
            *out_size = pool->size_concrete;
            *out_color = FPS_DECAL_COLOR_CONCRETE;
            break;
    }
}

EngineResult fps_impact_pool_add(FpsImpactPool *pool, const FpsFeedbackEvent *event, const FpsHospital *hospital)
{
    if (pool == NULL || pool->entries == NULL || event == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (event->kind != FPS_FEEDBACK_IMPACT) { return ENGINE_RESULT_OK; }
    if (vec3_length_sq(event->normal) < FPS_DECAL_MIN_NORM_SQ) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Vec3 norm = vec3_normalize(event->normal);
    Vec3 local_pos = event->position;
    Vec3 local_norm = norm;
    float size = FPS_DECAL_SIZE_CONCRETE;
    uint32_t color = FPS_DECAL_COLOR_CONCRETE;
    select_material_profile(pool, event->material, &size, &color);
    if (hospital != NULL) {
        FpsWorldSurface surface = {0};
        EngineResult res = fps_surface_query_receiver(hospital, event->target, &surface);
        if (res != ENGINE_RESULT_OK) { return ENGINE_RESULT_OK; }
        Mat4 inv = {0};
        if (!mat4_inverse(surface.transform, &inv)) { return ENGINE_RESULT_OK; }
        local_pos = mat4_transform_vec3(inv, event->position);
        local_norm = fps_decal_transform_normal_world_to_local(surface.transform, norm);
        if (!fps_decal_clip_footprint(surface.local_bounds, local_pos, local_norm, &size)) { return ENGINE_RESULT_OK; }
    }
    Vec3 local_tangent = {0};
    Vec3 local_bitangent = {0};
    fps_decal_build_tangent_frame(local_norm, &local_tangent, &local_bitangent);
    size_t slot = select_slot(pool);
    FpsDecalEntry *entry = &pool->entries[slot];
    entry->is_active = true;
    entry->material = event->material;
    entry->shot_id = event->shot_id;
    entry->sequence = ++pool->sequence_counter;
    entry->receiver = event->target;
    entry->local_position = local_pos;
    entry->local_normal = local_norm;
    entry->local_tangent = local_tangent;
    entry->local_bitangent = local_bitangent;
    entry->world_position = event->position;
    entry->world_normal = norm;
    entry->tangent = local_tangent;
    entry->bitangent = local_bitangent;
    entry->size = size;
    entry->age = FPS_F32_ZERO;
    entry->max_lifetime = pool->default_lifetime;
    entry->fade_duration = pool->fade_duration;
    entry->alpha = FPS_F32_ONE;
    entry->color = color;
    return ENGINE_RESULT_OK;
}

EngineResult fps_impact_pool_update(FpsImpactPool *pool, float delta_time, const FpsHospital *hospital)
{
    if (pool == NULL || pool->entries == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (delta_time < FPS_F32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    for (size_t i = SIZE_ZERO; i < pool->capacity; i += SIZE_ONE) {
        FpsDecalEntry *entry = &pool->entries[i];
        if (!entry->is_active) { continue; }
        entry->age += delta_time;
        if (entry->age >= entry->max_lifetime) {
            entry->is_active = false;
            if (pool->active_count > SIZE_ZERO) { pool->active_count -= SIZE_ONE; }
            continue;
        }
        if (hospital != NULL) {
            FpsWorldSurface surface = {0};
            EngineResult res = fps_surface_query_receiver(hospital, entry->receiver, &surface);
            if (res != ENGINE_RESULT_OK) {
                entry->is_active = false;
                if (pool->active_count > SIZE_ZERO) { pool->active_count -= SIZE_ONE; }
                continue;
            }
            entry->world_position = mat4_transform_vec3(surface.transform, entry->local_position);
            entry->world_normal = fps_decal_transform_normal_local_to_world(surface.transform, entry->local_normal);
            entry->tangent = vec3_normalize(mat4_transform_vec3_dir(surface.transform, entry->local_tangent));
            entry->bitangent = vec3_cross(entry->world_normal, entry->tangent);
        }
        float remaining = entry->max_lifetime - entry->age;
        if (remaining < entry->fade_duration && entry->fade_duration > FPS_F32_ZERO) {
            entry->alpha = remaining / entry->fade_duration;
            if (entry->alpha < FPS_F32_ZERO) { entry->alpha = FPS_F32_ZERO; }
        } else {
            entry->alpha = FPS_F32_ONE;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_impact_pool_purge_receiver(FpsImpactPool *pool, FpsObjectRef receiver)
{
    if (pool == NULL || pool->entries == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    for (size_t i = SIZE_ZERO; i < pool->capacity; i += SIZE_ONE) {
        FpsDecalEntry *entry = &pool->entries[i];
        if (entry->is_active && entry->receiver.kind == receiver.kind &&
            entry->receiver.index == receiver.index &&
            entry->receiver.generation == receiver.generation &&
            entry->receiver.session == receiver.session) {
            entry->is_active = false;
            if (pool->active_count > SIZE_ZERO) { pool->active_count -= SIZE_ONE; }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_impact_pool_extract_instances(
    const FpsImpactPool *pool,
    DecalPassInstance *out_instances,
    size_t capacity,
    size_t *out_count)
{
    if (pool == NULL || pool->entries == NULL || out_instances == NULL || out_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t count = SIZE_ZERO;
    for (size_t i = SIZE_ZERO; i < pool->capacity; i += SIZE_ONE) {
        const FpsDecalEntry *entry = &pool->entries[i];
        if (!entry->is_active || entry->alpha < DECAL_PASS_MIN_ALPHA) { continue; }
        if (count >= capacity) { break; }
        DecalPassInstance *inst = &out_instances[count];
        inst->world_position = entry->world_position;
        inst->world_normal = entry->world_normal;
        inst->tangent = entry->tangent;
        inst->bitangent = entry->bitangent;
        inst->local_hit = entry->local_position;
        inst->size = entry->size;
        inst->alpha = entry->alpha;
        inst->color = entry->color;
        inst->material_slot = entry->material;
        inst->receiver_id = (uint32_t)entry->receiver.index;
        inst->receiver_generation = (uint32_t)entry->receiver.generation;
        inst->session_id = (uint32_t)entry->receiver.session;
        count += SIZE_ONE;
    }
    *out_count = count;
    return ENGINE_RESULT_OK;
}
