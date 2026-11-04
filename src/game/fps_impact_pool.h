#ifndef GAME_FPS_IMPACT_POOL_H
#define GAME_FPS_IMPACT_POOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_feedback_events.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_impact_pool_defs.h"
#include "math/mat4.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "memory/allocator.h"
#include "renderer/passes_3d/decal_pass.h"
#include "vfs/vfs_context.h"

typedef struct FpsDecalConfig {
    size_t capacity;
    float default_lifetime;
    float fade_duration;
    float normal_offset;
    float size_concrete;
    float size_metal;
    float size_wood;
    float size_flesh;
} FpsDecalConfig;

typedef struct FpsDecalEntry {
    bool is_active;
    uint32_t material;
    uint64_t shot_id;
    uint64_t sequence;
    FpsObjectRef receiver;
    Vec3 local_position;
    Vec3 local_normal;
    Vec3 local_tangent;
    Vec3 local_bitangent;
    Vec3 world_position;
    Vec3 world_normal;
    Vec3 tangent;
    Vec3 bitangent;
    Vec3 local_vertices[DECAL_PASS_MAX_POLY_VERTS];
    Vec3 world_vertices[DECAL_PASS_MAX_POLY_VERTS];
    Vec2 uvs[DECAL_PASS_MAX_POLY_VERTS];
    uint32_t vertex_count;
    float size;
    float age;
    float max_lifetime;
    float fade_duration;
    float alpha;
    uint32_t color;
} FpsDecalEntry;

typedef struct FpsImpactPool {
    Allocator *allocator;
    FpsDecalEntry *entries;
    size_t capacity;
    size_t active_count;
    uint64_t sequence_counter;
    float default_lifetime;
    float fade_duration;
    float normal_offset;
    float size_concrete;
    float size_metal;
    float size_wood;
    float size_flesh;
} FpsImpactPool;

ENGINE_NODISCARD EngineResult fps_decal_config_load(
    Allocator *allocator, VfsContext *vfs, FpsDecalConfig *out_config);

ENGINE_NODISCARD EngineResult fps_impact_pool_init(
    FpsImpactPool *pool, Allocator *allocator, const FpsDecalConfig *config);

ENGINE_NODISCARD EngineResult fps_impact_pool_destroy(FpsImpactPool *pool);

ENGINE_NODISCARD EngineResult fps_impact_pool_reset(FpsImpactPool *pool);

ENGINE_NODISCARD EngineResult fps_impact_pool_add(
    FpsImpactPool *pool, const FpsFeedbackEvent *event, const FpsHospital *hospital);

ENGINE_NODISCARD EngineResult fps_impact_pool_update(
    FpsImpactPool *pool, float delta_time, const FpsHospital *hospital);

ENGINE_NODISCARD EngineResult fps_impact_pool_purge_receiver(
    FpsImpactPool *pool, FpsObjectRef receiver);

ENGINE_NODISCARD EngineResult fps_impact_pool_extract_instances(
    const FpsImpactPool *pool,
    DecalPassInstance *out_instances,
    size_t capacity,
    size_t *out_count);

#endif
