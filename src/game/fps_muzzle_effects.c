#include "game/fps_muzzle_effects.h"
#include <math.h>
#include <string.h>
#include "config/config_parser.h"
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "game/fps_surface_query.h"
#include "game/fps_weapon_defs.h"
#include "math/scalar_ops.h"

static uint32_t material_to_color(uint32_t material)
{
    if (material == FPS_MATERIAL_FLESH) { return FPS_EFFECTS_COLOR_BLOOD; }
    if (material == FPS_MATERIAL_METAL) { return FPS_EFFECTS_COLOR_SPARK; }
    if (material == FPS_MATERIAL_WOOD) { return FPS_EFFECTS_COLOR_WOOD; }
    return FPS_EFFECTS_COLOR_DUST;
}

static void spawn_tracer(FpsMuzzleEffects *effects, const FpsFeedbackEvent *event)
{
    uint32_t target_slot = FPS_EFFECTS_MAX_TRACERS;
    for (uint32_t i = U32_ZERO; i < FPS_EFFECTS_MAX_TRACERS; i += U32_ONE) {
        if (!effects->tracers[i].is_active) { target_slot = i; break; }
    }
    if (target_slot == FPS_EFFECTS_MAX_TRACERS) {
        target_slot = U32_ZERO;
        effects->overflow_count += U32_ONE;
    }
    FpsTracer *tracer = &effects->tracers[target_slot];
    tracer->shot_id = event->shot_id;
    tracer->origin = event->origin;
    tracer->end_point = event->position;
    tracer->lifetime = FPS_F32_ZERO;
    float dist = vec3_distance(event->origin, event->position);
    float duration = dist > FPS_EFFECTS_EPSILON ? (dist / effects->config.tracer_speed) : effects->config.tracer_lifetime;
    tracer->max_lifetime = math_min_f32(duration, effects->config.tracer_lifetime);
    tracer->thickness = effects->config.tracer_thickness;
    tracer->color = FPS_EFFECTS_COLOR_TRACER;
    tracer->is_active = true;
}

static void spawn_flash(FpsMuzzleEffects *effects, const FpsFeedbackEvent *event)
{
    uint32_t slot = FPS_EFFECTS_MAX_FLASHES;
    for (uint32_t i = U32_ZERO; i < FPS_EFFECTS_MAX_FLASHES; i += U32_ONE) {
        if (!effects->flashes[i].is_active) { slot = i; break; }
    }
    if (slot == FPS_EFFECTS_MAX_FLASHES) { slot = U32_ZERO; }
    FpsMuzzleFlash *flash = &effects->flashes[slot];
    flash->shot_id = event->shot_id;
    flash->weapon_type = event->weapon;
    flash->position = event->origin;
    flash->lifetime = FPS_F32_ZERO;
    flash->max_lifetime = effects->config.flash_duration;
    flash->scale = effects->config.flash_scale;
    flash->color = FPS_EFFECTS_COLOR_FLASH;
    flash->is_active = true;
}

static void spawn_particles(FpsMuzzleEffects *effects, const FpsFeedbackEvent *event)
{
    uint32_t color = material_to_color(event->material);
    Vec3 norm = event->normal;
    if (vec3_length_sq(norm) <= FPS_EFFECTS_EPSILON) { norm = (Vec3){FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO}; }
    for (uint32_t p = U32_ZERO; p < FPS_EFFECTS_PARTICLES_PER_IMPACT; p += U32_ONE) {
        uint32_t slot = FPS_EFFECTS_MAX_PARTICLES;
        for (uint32_t i = U32_ZERO; i < FPS_EFFECTS_MAX_PARTICLES; i += U32_ONE) {
            if (!effects->particles[i].is_active) { slot = i; break; }
        }
        if (slot == FPS_EFFECTS_MAX_PARTICLES) {
            slot = p;
            effects->overflow_count += U32_ONE;
        }
        float spread_factor = (float)p / (float)FPS_EFFECTS_PARTICLES_PER_IMPACT;
        float angle = spread_factor * MATH_PI_F32 * FPS_F32_TWO;
        Vec3 vel = vec3_add(vec3_scale(norm, FPS_EFFECTS_PARTICLE_SPEED),
            vec3_create(cosf(angle) * FPS_F32_TWO, sinf(angle) * FPS_F32_TWO, cosf(angle) * sinf(angle)));
        FpsImpactParticle *particle = &effects->particles[slot];
        particle->position = event->position;
        particle->velocity = vel;
        particle->lifetime = FPS_F32_ZERO;
        particle->max_lifetime = effects->config.particle_lifetime;
        particle->scale = FPS_EFFECTS_PARTICLE_SCALE;
        particle->color = color;
        particle->is_active = true;
    }
}

EngineResult fps_muzzle_effects_init(FpsMuzzleEffects *effects, const FpsMuzzleEffectsConfig *config)
{
    if (effects == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memset(effects, BYTE_ZERO, sizeof(*effects));
    if (config != NULL) {
        effects->config = *config;
    } else {
        effects->config = (FpsMuzzleEffectsConfig){
            FPS_EFFECTS_TRACER_SPEED_DEFAULT, FPS_EFFECTS_TRACER_LIFETIME_DEFAULT,
            FPS_EFFECTS_TRACER_THICKNESS_DEFAULT, FPS_EFFECTS_FLASH_DURATION_DEFAULT,
            FPS_EFFECTS_FLASH_SCALE_DEFAULT, FPS_EFFECTS_PARTICLE_LIFETIME_DEFAULT, FPS_EFFECTS_GRAVITY
        };
    }
    return fps_muzzle_effects_reset(effects, U32_ONE);
}

EngineResult fps_muzzle_effects_reset(FpsMuzzleEffects *effects, uint32_t session)
{
    if (effects == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memset(effects->tracers, BYTE_ZERO, sizeof(effects->tracers));
    memset(effects->flashes, BYTE_ZERO, sizeof(effects->flashes));
    memset(effects->particles, BYTE_ZERO, sizeof(effects->particles));
    effects->last_consumed_shot_id = U64_ZERO;
    effects->last_consumed_sequence = U64_ZERO;
    effects->active_tracer_count = U32_ZERO;
    effects->active_flash_count = U32_ZERO;
    effects->active_particle_count = U32_ZERO;
    effects->overflow_count = U32_ZERO;
    effects->session = session;
    return ENGINE_RESULT_OK;
}

EngineResult fps_muzzle_effects_consume_event(FpsMuzzleEffects *effects, const FpsFeedbackEvent *event)
{
    if (effects == NULL || event == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (event->session != effects->session) {
        EngineResult status = fps_muzzle_effects_reset(effects, event->session);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    if (event->sequence <= effects->last_consumed_sequence && effects->last_consumed_sequence > U64_ZERO) {
        return ENGINE_RESULT_OK;
    }
    effects->last_consumed_sequence = event->sequence;
    if (event->kind == FPS_FEEDBACK_SHOT) {
        if (event->weapon == FPS_WEAPON_KNIFE) { return ENGINE_RESULT_OK; }
        if (event->shot_id != effects->last_consumed_shot_id) {
            effects->last_consumed_shot_id = event->shot_id;
            spawn_flash(effects, event);
        }
        spawn_tracer(effects, event);
    } else if (event->kind == FPS_FEEDBACK_IMPACT) {
        spawn_particles(effects, event);
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_muzzle_effects_update(FpsMuzzleEffects *effects, float delta_time)
{
    if (effects == NULL || !isfinite(delta_time) || delta_time < FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t active_tracers = U32_ZERO;
    for (uint32_t i = U32_ZERO; i < FPS_EFFECTS_MAX_TRACERS; i += U32_ONE) {
        if (!effects->tracers[i].is_active) { continue; }
        effects->tracers[i].lifetime += delta_time;
        if (effects->tracers[i].lifetime >= effects->tracers[i].max_lifetime) {
            effects->tracers[i].is_active = false;
        } else {
            active_tracers += U32_ONE;
        }
    }
    effects->active_tracer_count = active_tracers;

    uint32_t active_flashes = U32_ZERO;
    for (uint32_t i = U32_ZERO; i < FPS_EFFECTS_MAX_FLASHES; i += U32_ONE) {
        if (!effects->flashes[i].is_active) { continue; }
        effects->flashes[i].lifetime += delta_time;
        if (effects->flashes[i].lifetime >= effects->flashes[i].max_lifetime) {
            effects->flashes[i].is_active = false;
        } else {
            active_flashes += U32_ONE;
        }
    }
    effects->active_flash_count = active_flashes;

    uint32_t active_parts = U32_ZERO;
    for (uint32_t i = U32_ZERO; i < FPS_EFFECTS_MAX_PARTICLES; i += U32_ONE) {
        if (!effects->particles[i].is_active) { continue; }
        effects->particles[i].lifetime += delta_time;
        if (effects->particles[i].lifetime >= effects->particles[i].max_lifetime) {
            effects->particles[i].is_active = false;
        } else {
            effects->particles[i].position = vec3_add(effects->particles[i].position,
                vec3_scale(effects->particles[i].velocity, delta_time));
            effects->particles[i].velocity.y -= effects->config.particle_gravity * delta_time;
            active_parts += U32_ONE;
        }
    }
    effects->active_particle_count = active_parts;
    return ENGINE_RESULT_OK;
}

EngineResult fps_muzzle_effects_config_load(Allocator *allocator, VfsContext *vfs, FpsMuzzleEffectsConfig *out_config)
{
    if (allocator == NULL || vfs == NULL || out_config == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_config = (FpsMuzzleEffectsConfig){
        FPS_EFFECTS_TRACER_SPEED_DEFAULT, FPS_EFFECTS_TRACER_LIFETIME_DEFAULT,
        FPS_EFFECTS_TRACER_THICKNESS_DEFAULT, FPS_EFFECTS_FLASH_DURATION_DEFAULT,
        FPS_EFFECTS_FLASH_SCALE_DEFAULT, FPS_EFFECTS_PARTICLE_LIFETIME_DEFAULT, FPS_EFFECTS_GRAVITY
    };
    return ENGINE_RESULT_OK;
}
