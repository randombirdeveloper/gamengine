#include "game/fps_throwables.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_surface_query.h"
#include "math/math_defs.h"
#include "math/ray3.h"
#include "math/scalar_ops.h"

EngineResult fps_throwables_init(FpsThrowableWorld *world, const FpsThrowableTuning *tuning)
{
    if (world == NULL || fps_throwable_tuning_validate(tuning) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsThrowableWorld initialized = {0};
    initialized.tuning = *tuning;
    initialized.inventory[FPS_THROWABLE_KIND_GRENADE] = tuning->initial_grenades;
    initialized.inventory[FPS_THROWABLE_KIND_FLASH] = tuning->initial_flashes;
    initialized.inventory[FPS_THROWABLE_KIND_ROCK] = FPS_THROWABLE_INITIAL_ROCKS;
    initialized.next_generation = FPS_U32_ONE;
    *world = initialized;
    return ENGINE_RESULT_OK;
}

static bool allocate_slot(const FpsThrowableWorld *world, uint32_t *out_slot)
{
    for (uint32_t index = FPS_U32_ZERO; index < FPS_THROWABLE_CAPACITY; index += FPS_U32_ONE) {
        if (!world->items[index].is_active) {
            *out_slot = index;
            return true;
        }
    }
    return false;
}

static void launch_projectile(
    FpsThrowableWorld *world, const FpsPlayer *player, uint32_t slot, uint32_t kind,
    float speed, float upward_speed, float fuse_seconds, FpsThrowable *out_item)
{
    float yaw = math_deg_to_rad_f32(player->yaw_degrees);
    float pitch = math_deg_to_rad_f32(player->pitch_degrees);
    Quat view = quat_from_euler(pitch, yaw, FPS_F32_ZERO);
    Vec3 forward = quat_rotate_vec3(view, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    Vec3 eye = player->position;
    eye.y += player->current_eye_height;
    FpsThrowable item = {0};
    item.position = vec3_add(eye, vec3_scale(forward, FPS_F32_HALF));
    item.velocity = vec3_add(vec3_scale(forward, speed),
        vec3_create(FPS_F32_ZERO, upward_speed, FPS_F32_ZERO));
    item.rotation = quat_identity();
    item.fuse_remaining = fuse_seconds;
    item.kind = kind;
    item.generation = world->next_generation;
    item.is_active = true;
    world->next_generation = world->next_generation == UINT32_MAX ? FPS_U32_ONE : world->next_generation + FPS_U32_ONE;
    *out_item = item;
    (void)slot;
}

EngineResult fps_throwables_throw(
    FpsThrowableWorld *world, const FpsPlayer *player, uint32_t kind, bool *out_thrown)
{
    if (world == NULL || player == NULL || out_thrown == NULL ||
        kind >= FPS_THROWABLE_KIND_WEAPON ||
        fps_throwable_tuning_validate(&world->tuning) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_thrown = false;
    if (world->inventory[kind] == FPS_U32_ZERO) { return ENGINE_RESULT_OK; }
    uint32_t slot = FPS_THROWABLE_CAPACITY;
    if (!allocate_slot(world, &slot)) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    float speed = FPS_THROWABLE_ROCK_THROW_SPEED;
    float upward = FPS_THROWABLE_ROCK_UPWARD_SPEED;
    float fuse = FPS_THROWABLE_ROCK_FUSE_SECONDS;
    if (kind < FPS_THROWABLE_KIND_COUNT) {
        const FpsThrowableKindTuning *kt = &world->tuning.kinds[kind];
        speed = kt->throw_speed;
        upward = kt->upward_speed;
        fuse = kt->fuse_seconds;
    } else if (kind == FPS_THROWABLE_KIND_SMOKE) {
        speed = FPS_THROWABLE_SMOKE_THROW_SPEED;
        upward = FPS_THROWABLE_SMOKE_UPWARD_SPEED;
        fuse = FPS_THROWABLE_SMOKE_FUSE_SECONDS;
    }
    FpsThrowable item = {0};
    launch_projectile(world, player, slot, kind, speed, upward, fuse, &item);
    world->items[slot] = item;
    world->inventory[kind] -= FPS_U32_ONE;
    *out_thrown = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_throwables_throw_weapon(
    FpsThrowableWorld *world, const FpsPlayer *player, FpsWeaponInventory *weapons, bool *out_thrown)
{
    if (world == NULL || player == NULL || weapons == NULL || out_thrown == NULL ||
        fps_throwable_tuning_validate(&world->tuning) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_thrown = false;
    uint32_t wtype = weapons->active_slot;
    if (wtype >= FPS_WEAPON_COUNT || wtype == FPS_WEAPON_KNIFE || !weapons->slots[wtype].is_unlocked) {
        return ENGINE_RESULT_OK;
    }
    uint32_t slot = FPS_THROWABLE_CAPACITY;
    if (!allocate_slot(world, &slot)) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    FpsWeaponSlot *wslot = &weapons->slots[wtype];
    engine_result_ignore(fps_weapon_cancel_attacks(weapons));
    engine_result_ignore(fps_reload_state_cancel(&wslot->reload));
    FpsThrowable item = {0};
    launch_projectile(world, player, slot, FPS_THROWABLE_KIND_WEAPON,
        FPS_THROWABLE_WEAPON_THROW_SPEED, FPS_THROWABLE_WEAPON_UPWARD_SPEED,
        FPS_THROWABLE_WEAPON_FUSE_SECONDS, &item);
    item.weapon_type = wtype;
    item.current_mag = wslot->current_mag;
    item.reserve_ammo = wslot->reserve_ammo;
    world->items[slot] = item;
    wslot->is_unlocked = false;
    wslot->current_mag = FPS_U32_ZERO;
    wslot->reserve_ammo = FPS_U32_ZERO;
    wslot->is_reloading = false;
    wslot->reload_timer = FPS_F32_ZERO;
    if (weapons->loadout[FPS_LOADOUT_SLOT_PRIMARY] == wtype) {
        weapons->loadout[FPS_LOADOUT_SLOT_PRIMARY] = FPS_WEAPON_COUNT;
    } else if (weapons->loadout[FPS_LOADOUT_SLOT_SECONDARY] == wtype) {
        weapons->loadout[FPS_LOADOUT_SLOT_SECONDARY] = FPS_WEAPON_COUNT;
    }
    uint32_t next_slot = FPS_WEAPON_KNIFE;
    if (weapons->loadout[FPS_LOADOUT_SLOT_PRIMARY] < FPS_WEAPON_COUNT &&
        weapons->slots[weapons->loadout[FPS_LOADOUT_SLOT_PRIMARY]].is_unlocked) {
        next_slot = weapons->loadout[FPS_LOADOUT_SLOT_PRIMARY];
        weapons->active_loadout_slot = FPS_LOADOUT_SLOT_PRIMARY;
    } else if (weapons->loadout[FPS_LOADOUT_SLOT_SECONDARY] < FPS_WEAPON_COUNT &&
        weapons->slots[weapons->loadout[FPS_LOADOUT_SLOT_SECONDARY]].is_unlocked) {
        next_slot = weapons->loadout[FPS_LOADOUT_SLOT_SECONDARY];
        weapons->active_loadout_slot = FPS_LOADOUT_SLOT_SECONDARY;
    } else {
        weapons->active_loadout_slot = FPS_LOADOUT_SLOT_KNIFE;
    }
    weapons->active_slot = next_slot;
    *out_thrown = true;
    return ENGINE_RESULT_OK;
}

static void collide(
    FpsThrowable *item, const FpsHospital *hospital, const FpsBuildWallManager *build_walls, Vec3 next, float bounce)
{
    Vec3 motion = vec3_sub(next, item->position);
    float distance = vec3_length(motion);
    if (distance <= FPS_THROWABLE_COLLISION_EPSILON) { item->position = next; return; }
    FpsSurfaceHit hit = {0};
    Ray3 ray = ray3_create(item->position, motion);
    bool has_hit = fps_surface_query_ray(hospital, ray, distance, &hit) == ENGINE_RESULT_OK && hit.hit;
    float wall_dist = distance;
    uint32_t wall_idx = FPS_U32_ZERO;
    if (build_walls != NULL && fps_build_wall_raycast(build_walls, ray, distance, &wall_dist, &wall_idx) == ENGINE_RESULT_OK &&
        (!has_hit || wall_dist < hit.distance)) {
        float yaw = math_deg_to_rad_f32(build_walls->walls[wall_idx].yaw_degrees);
        Vec3 n = vec3_create(sinf(yaw), FPS_F32_ZERO, cosf(yaw));
        if (vec3_dot(motion, n) > FPS_F32_ZERO) { n = vec3_sub(vec3_zero(), n); }
        hit = (FpsSurfaceHit){.hit = true, .distance = wall_dist, .normal = n, .position = ray3_at(ray, wall_dist)};
        has_hit = true;
    }
    if (has_hit) {
        float projected = vec3_dot(item->velocity, hit.normal);
        item->velocity = vec3_scale(vec3_sub(item->velocity, vec3_scale(hit.normal, FPS_F32_TWO * projected)), bounce);
        item->position = vec3_add(hit.position, vec3_scale(hit.normal, FPS_THROWABLE_COLLISION_EPSILON));
    } else {
        item->position = next;
    }
}

EngineResult fps_throwables_step_walls(
    FpsThrowableWorld *world, const FpsHospital *hospital, const FpsBuildWallManager *build_walls,
    float delta_time, FpsThrowableExplosionBatch *out_explosions)
{
    if (world == NULL || hospital == NULL || out_explosions == NULL || !isfinite(delta_time) ||
        delta_time < FPS_F32_ZERO || fps_throwable_tuning_validate(&world->tuning) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsThrowableExplosionBatch batch = {0};
    world->flash_alpha = math_clamp_f32(world->flash_alpha - delta_time / world->tuning.flash_seconds, FPS_F32_ZERO, FPS_F32_ONE);
    for (uint32_t index = FPS_U32_ZERO; index < FPS_THROWABLE_CAPACITY; index += FPS_U32_ONE) {
        FpsThrowable *item = &world->items[index];
        if (!item->is_active) { continue; }
        item->velocity.y -= world->tuning.gravity * delta_time;
        item->velocity = vec3_scale(item->velocity, powf(world->tuning.drag, delta_time));
        collide(item, hospital, build_walls, vec3_add(item->position, vec3_scale(item->velocity, delta_time)), world->tuning.bounce);
        if (item->position.y < world->tuning.floor_y) {
            item->position.y = world->tuning.floor_y;
            item->velocity.y = fabsf(item->velocity.y) * world->tuning.bounce;
        }
        float spin = math_deg_to_rad_f32(FPS_THROWABLE_ROTATION_SCALE * delta_time);
        item->rotation = quat_normalize(quat_mul(item->rotation, quat_from_euler(spin, spin * FPS_F32_HALF, spin)));
        item->fuse_remaining -= delta_time;
        if (item->fuse_remaining > FPS_F32_ZERO) { continue; }
        if (batch.count >= FPS_THROWABLE_EXPLOSION_CAPACITY) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
        FpsThrowableExplosion explosion = {.position = item->position, .kind = item->kind, .weapon_type = item->weapon_type,
            .current_mag = item->current_mag, .reserve_ammo = item->reserve_ammo, .source_id = FPS_THROWABLE_SOURCE_BASE + item->generation,
            .slot = index, .generation = item->generation};
        if (item->kind == FPS_THROWABLE_KIND_GRENADE) {
            explosion.radius = world->tuning.grenade_radius;
            explosion.damage = world->tuning.grenade_damage;
        } else if (item->kind == FPS_THROWABLE_KIND_FLASH) {
            explosion.radius = world->tuning.flash_radius;
        } else if (item->kind == FPS_THROWABLE_KIND_SMOKE) {
            explosion.radius = FPS_THROWABLE_SMOKE_RADIUS;
        } else if (item->kind == FPS_THROWABLE_KIND_WEAPON) {
            explosion.radius = FPS_THROWABLE_WEAPON_NOISE_RADIUS;
            explosion.damage = FPS_THROWABLE_WEAPON_IMPACT_DAMAGE;
        } else {
            explosion.radius = FPS_THROWABLE_ROCK_NOISE_RADIUS;
            explosion.damage = FPS_THROWABLE_ROCK_IMPACT_DAMAGE;
        }
        batch.entries[batch.count++] = explosion;
    }
    for (uint32_t i = FPS_U32_ZERO; i < FPS_THROWABLE_SMOKE_CLOUD_CAPACITY; i += FPS_U32_ONE) {
        if (!world->clouds[i].is_active) { continue; }
        world->clouds[i].remaining_seconds -= delta_time;
        if (world->clouds[i].remaining_seconds <= FPS_F32_ZERO) { world->clouds[i].is_active = false; }
    }
    *out_explosions = batch;
    return ENGINE_RESULT_OK;
}

EngineResult fps_throwables_step(
    FpsThrowableWorld *world, const FpsHospital *hospital, float delta_time, FpsThrowableExplosionBatch *out_explosions)
{
    return fps_throwables_step_walls(world, hospital, NULL, delta_time, out_explosions);
}

EngineResult fps_throwables_acknowledge(
    FpsThrowableWorld *world, const FpsThrowableExplosion *explosion)
{
    if (world == NULL || explosion == NULL || explosion->slot >= FPS_THROWABLE_CAPACITY) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsThrowable *item = &world->items[explosion->slot];
    if (item->is_active && item->generation == explosion->generation) {
        item->is_active = false;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_throwables_spawn_smoke(
    FpsThrowableWorld *world, Vec3 position, float radius, float duration_seconds)
{
    if (world == NULL || radius <= FPS_F32_ZERO || duration_seconds <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t target_slot = FPS_THROWABLE_SMOKE_CLOUD_CAPACITY;
    for (uint32_t i = FPS_U32_ZERO; i < FPS_THROWABLE_SMOKE_CLOUD_CAPACITY; i += FPS_U32_ONE) {
        if (!world->clouds[i].is_active) { target_slot = i; break; }
    }
    if (target_slot == FPS_THROWABLE_SMOKE_CLOUD_CAPACITY) {
        target_slot = FPS_U32_ZERO;
    }
    world->clouds[target_slot] = (FpsSmokeCloud){
        .position = position,
        .radius = radius,
        .remaining_seconds = duration_seconds,
        .total_seconds = duration_seconds,
        .is_active = true
    };
    return ENGINE_RESULT_OK;
}

bool fps_throwables_is_point_in_smoke(const FpsThrowableWorld *world, Vec3 point)
{
    if (world == NULL) { return false; }
    for (uint32_t i = FPS_U32_ZERO; i < FPS_THROWABLE_SMOKE_CLOUD_CAPACITY; i += FPS_U32_ONE) {
        if (!world->clouds[i].is_active) { continue; }
        if (vec3_distance(world->clouds[i].position, point) <= world->clouds[i].radius) {
            return true;
        }
    }
    return false;
}

bool fps_throwables_is_line_in_smoke(const FpsThrowableWorld *world, Vec3 start, Vec3 end)
{
    if (world == NULL) { return false; }
    Vec3 d = vec3_sub(end, start);
    float len_sq = vec3_dot(d, d);
    for (uint32_t i = FPS_U32_ZERO; i < FPS_THROWABLE_SMOKE_CLOUD_CAPACITY; i += FPS_U32_ONE) {
        if (!world->clouds[i].is_active) { continue; }
        Vec3 c = world->clouds[i].position;
        float r = world->clouds[i].radius;
        if (len_sq <= FPS_THROWABLE_COLLISION_EPSILON) {
            if (vec3_distance(start, c) <= r) { return true; }
            continue;
        }
        float t = math_clamp_f32(vec3_dot(vec3_sub(c, start), d) / len_sq, FPS_F32_ZERO, FPS_F32_ONE);
        Vec3 projection = vec3_add(start, vec3_scale(d, t));
        if (vec3_distance(projection, c) <= r) { return true; }
    }
    return false;
}
