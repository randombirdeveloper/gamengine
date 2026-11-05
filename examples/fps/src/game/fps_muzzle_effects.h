#ifndef GAME_FPS_MUZZLE_EFFECTS_H
#define GAME_FPS_MUZZLE_EFFECTS_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_feedback_events.h"
#include "game/fps_muzzle_effects_defs.h"
#include "math/vec3.h"
#include "memory/allocator.h"
#include "renderer/passes_3d/tracer_pass.h"
#include "vfs/vfs_context.h"

typedef struct FpsTracer {
    uint64_t shot_id;
    Vec3 origin;
    Vec3 end_point;
    float lifetime;
    float max_lifetime;
    float thickness;
    uint32_t color;
    bool is_active;
} FpsTracer;

typedef struct FpsMuzzleFlash {
    uint64_t shot_id;
    uint32_t weapon_type;
    Vec3 position;
    float lifetime;
    float max_lifetime;
    float scale;
    uint32_t color;
    bool is_active;
} FpsMuzzleFlash;

typedef struct FpsImpactParticle {
    Vec3 position;
    Vec3 velocity;
    float lifetime;
    float max_lifetime;
    float scale;
    uint32_t color;
    bool is_active;
} FpsImpactParticle;

typedef struct FpsMuzzleEffectsConfig {
    float tracer_speed;
    float tracer_lifetime;
    float tracer_thickness;
    float flash_duration;
    float flash_scale;
    float particle_lifetime;
    float particle_gravity;
} FpsMuzzleEffectsConfig;

typedef struct FpsMuzzleEffects {
    FpsTracer tracers[FPS_EFFECTS_MAX_TRACERS];
    FpsMuzzleFlash flashes[FPS_EFFECTS_MAX_FLASHES];
    FpsImpactParticle particles[FPS_EFFECTS_MAX_PARTICLES];
    FpsMuzzleEffectsConfig config;
    uint64_t last_consumed_shot_id;
    uint64_t last_consumed_sequence;
    uint32_t active_tracer_count;
    uint32_t active_flash_count;
    uint32_t active_particle_count;
    uint32_t overflow_count;
    uint32_t session;
} FpsMuzzleEffects;

ENGINE_NODISCARD EngineResult fps_muzzle_effects_init(
    FpsMuzzleEffects *effects,
    const FpsMuzzleEffectsConfig *config);

ENGINE_NODISCARD EngineResult fps_muzzle_effects_reset(
    FpsMuzzleEffects *effects,
    uint32_t session);

ENGINE_NODISCARD EngineResult fps_muzzle_effects_consume_event(
    FpsMuzzleEffects *effects,
    const FpsFeedbackEvent *event);

ENGINE_NODISCARD EngineResult fps_muzzle_effects_update(
    FpsMuzzleEffects *effects,
    float delta_time);

ENGINE_NODISCARD EngineResult fps_muzzle_effects_sync_muzzle(
    FpsMuzzleEffects *effects,
    Vec3 muzzle_position);

ENGINE_NODISCARD EngineResult fps_muzzle_effects_config_load(
    Allocator *allocator,
    VfsContext *vfs,
    FpsMuzzleEffectsConfig *out_config);

typedef struct FpsMuzzleEffectsExtractParam {
    TracerLineInstance *tracers;
    size_t tracer_capacity;
    BillboardCubeInstance *flashes;
    size_t flash_capacity;
    BillboardCubeInstance *particles;
    size_t particle_capacity;
} FpsMuzzleEffectsExtractParam;

ENGINE_NODISCARD EngineResult fps_muzzle_effects_extract_instances(
    const FpsMuzzleEffects *effects,
    TracerPassInstances *out_instances,
    const FpsMuzzleEffectsExtractParam *param);

#endif
