#include "game/fps_throwables.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_surface_query.h"
#include "math/math_defs.h"
#include "math/ray3.h"
#include "math/scalar_ops.h"

static bool tuning_valid(const FpsThrowableTuning *tuning)
{
    return tuning != NULL && isfinite(tuning->gravity) && tuning->gravity >= FPS_F32_ZERO &&
        isfinite(tuning->drag) && tuning->drag >= FPS_F32_ZERO && tuning->drag <= FPS_F32_ONE &&
        isfinite(tuning->bounce) && tuning->bounce >= FPS_F32_ZERO && tuning->bounce <= FPS_F32_ONE &&
        isfinite(tuning->floor_y) && isfinite(tuning->throw_speed) && tuning->throw_speed > FPS_F32_ZERO &&
        isfinite(tuning->upward_speed) && isfinite(tuning->fuse_seconds) && tuning->fuse_seconds > FPS_F32_ZERO &&
        isfinite(tuning->grenade_radius) && tuning->grenade_radius > FPS_F32_ZERO &&
        isfinite(tuning->flash_radius) && tuning->flash_radius > FPS_F32_ZERO &&
        isfinite(tuning->flash_seconds) && tuning->flash_seconds > FPS_F32_ZERO &&
        isfinite(tuning->model_scale) && tuning->model_scale > FPS_F32_ZERO &&
        tuning->grenade_damage > FPS_U32_ZERO && tuning->initial_grenades <= FPS_THROWABLE_CAPACITY &&
        tuning->initial_flashes <= FPS_THROWABLE_CAPACITY;
}

EngineResult fps_throwables_init(FpsThrowableWorld *world, const FpsThrowableTuning *tuning)
{
    if (world == NULL || !tuning_valid(tuning)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsThrowableWorld initialized = {0};
    initialized.tuning = *tuning;
    initialized.inventory[FPS_THROWABLE_KIND_GRENADE] = tuning->initial_grenades;
    initialized.inventory[FPS_THROWABLE_KIND_FLASH] = tuning->initial_flashes;
    initialized.next_generation = FPS_U32_ONE;
    *world = initialized;
    return ENGINE_RESULT_OK;
}

EngineResult fps_throwables_throw(
    FpsThrowableWorld *world, const FpsPlayer *player, uint32_t kind, bool *out_thrown)
{
    if (world == NULL || player == NULL || out_thrown == NULL || kind >= FPS_THROWABLE_KIND_COUNT ||
        !tuning_valid(&world->tuning)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_thrown = false;
    if (world->inventory[kind] == FPS_U32_ZERO) { return ENGINE_RESULT_OK; }
    uint32_t slot = FPS_THROWABLE_CAPACITY;
    for (uint32_t index = FPS_U32_ZERO; index < FPS_THROWABLE_CAPACITY; index += FPS_U32_ONE) {
        if (!world->items[index].is_active) { slot = index; break; }
    }
    if (slot == FPS_THROWABLE_CAPACITY) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    float yaw = math_deg_to_rad_f32(player->yaw_degrees);
    float pitch = math_deg_to_rad_f32(player->pitch_degrees);
    Quat view = quat_from_euler(pitch, yaw, FPS_F32_ZERO);
    Vec3 forward = quat_rotate_vec3(view, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    Vec3 eye = player->position;
    eye.y += player->current_eye_height;
    FpsThrowable item = {0};
    item.position = vec3_add(eye, vec3_scale(forward, FPS_F32_HALF));
    item.velocity = vec3_add(vec3_scale(forward, world->tuning.throw_speed),
        vec3_create(FPS_F32_ZERO, world->tuning.upward_speed, FPS_F32_ZERO));
    item.rotation = quat_identity();
    item.fuse_remaining = world->tuning.fuse_seconds;
    item.kind = kind;
    item.generation = world->next_generation;
    item.is_active = true;
    world->next_generation = world->next_generation == UINT32_MAX ? FPS_U32_ONE : world->next_generation + FPS_U32_ONE;
    world->items[slot] = item;
    world->inventory[kind] -= FPS_U32_ONE;
    *out_thrown = true;
    return ENGINE_RESULT_OK;
}

static void collide(FpsThrowable *item, const FpsHospital *hospital, Vec3 next, float bounce)
{
    Vec3 motion = vec3_sub(next, item->position);
    float distance = vec3_length(motion);
    if (distance <= FPS_THROWABLE_COLLISION_EPSILON) { item->position = next; return; }
    FpsSurfaceHit hit = {0};
    Ray3 ray = ray3_create(item->position, motion);
    if (fps_surface_query_ray(hospital, ray, distance, &hit) == ENGINE_RESULT_OK && hit.hit) {
        float projected = vec3_dot(item->velocity, hit.normal);
        item->velocity = vec3_scale(vec3_sub(item->velocity,
            vec3_scale(hit.normal, FPS_F32_TWO * projected)), bounce);
        item->position = vec3_add(hit.position, vec3_scale(hit.normal, FPS_THROWABLE_COLLISION_EPSILON));
    } else {
        item->position = next;
    }
}

EngineResult fps_throwables_step(
    FpsThrowableWorld *world, const FpsHospital *hospital, float delta_time,
    FpsThrowableExplosionBatch *out_explosions)
{
    if (world == NULL || hospital == NULL || out_explosions == NULL || !isfinite(delta_time) ||
        delta_time < FPS_F32_ZERO || !tuning_valid(&world->tuning)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsThrowableExplosionBatch batch = {0};
    world->flash_alpha = math_clamp_f32(world->flash_alpha - delta_time / world->tuning.flash_seconds,
        FPS_F32_ZERO, FPS_F32_ONE);
    for (uint32_t index = FPS_U32_ZERO; index < FPS_THROWABLE_CAPACITY; index += FPS_U32_ONE) {
        FpsThrowable *item = &world->items[index];
        if (!item->is_active) { continue; }
        item->velocity.y -= world->tuning.gravity * delta_time;
        item->velocity = vec3_scale(item->velocity, powf(world->tuning.drag, delta_time));
        collide(item, hospital, vec3_add(item->position, vec3_scale(item->velocity, delta_time)), world->tuning.bounce);
        if (item->position.y < world->tuning.floor_y) {
            item->position.y = world->tuning.floor_y;
            item->velocity.y = fabsf(item->velocity.y) * world->tuning.bounce;
        }
        float spin = math_deg_to_rad_f32(FPS_THROWABLE_ROTATION_SCALE * delta_time);
        item->rotation = quat_normalize(quat_mul(item->rotation,
            quat_from_euler(spin, spin * FPS_F32_HALF, spin)));
        item->fuse_remaining -= delta_time;
        if (item->fuse_remaining > FPS_F32_ZERO) { continue; }
        if (batch.count >= FPS_THROWABLE_EXPLOSION_CAPACITY) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
        FpsThrowableExplosion explosion = {0};
        explosion.position = item->position;
        explosion.kind = item->kind;
        explosion.radius = item->kind == FPS_THROWABLE_KIND_GRENADE ?
            world->tuning.grenade_radius : world->tuning.flash_radius;
        explosion.damage = item->kind == FPS_THROWABLE_KIND_GRENADE ? world->tuning.grenade_damage : FPS_U32_ZERO;
        explosion.source_id = FPS_THROWABLE_SOURCE_BASE + item->generation;
        batch.entries[batch.count++] = explosion;
        item->is_active = false;
    }
    *out_explosions = batch;
    return ENGINE_RESULT_OK;
}
