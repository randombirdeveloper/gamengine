#include "game/fps_save_slot_state.h"
#include <string.h>
#include "core/core_defs.h"

static void capture_walls(const FpsBuildWallManager *source, FpsSavedBuildWalls *target)
{
    target->active_count = source->active_count;
    target->next_generation = source->next_generation;
    for (uint32_t index = U32_ZERO; index < FPS_BUILD_WALL_CAPACITY; index += U32_ONE) {
        target->walls[index].position = source->walls[index].position;
        target->walls[index].yaw_degrees = source->walls[index].yaw_degrees;
        target->walls[index].health = source->walls[index].health;
        target->walls[index].max_health = source->walls[index].max_health;
        target->walls[index].crack_stage = source->walls[index].crack_stage;
        target->walls[index].generation = source->walls[index].generation;
        target->walls[index].is_active = source->walls[index].is_active;
    }
}

static void restore_walls(const FpsSavedBuildWalls *source, FpsBuildWallManager *target)
{
    target->active_count = source->active_count;
    target->next_generation = source->next_generation;
    target->placement_aim_blocked = false;
    for (uint32_t index = U32_ZERO; index < FPS_BUILD_WALL_CAPACITY; index += U32_ONE) {
        target->walls[index] = (FpsBuildWall)CORE_ZERO_INIT;
        target->walls[index].position = source->walls[index].position;
        target->walls[index].yaw_degrees = source->walls[index].yaw_degrees;
        target->walls[index].health = source->walls[index].health;
        target->walls[index].max_health = source->walls[index].max_health;
        target->walls[index].crack_stage = source->walls[index].crack_stage;
        target->walls[index].generation = source->walls[index].generation;
        target->walls[index].is_active = source->walls[index].is_active;
    }
}

EngineResult fps_save_slot_state_capture(const FpsGame *game, FpsSaveSlotPayload *payload)
{
    if (game == NULL || payload == NULL || game->build_walls.active_count > FPS_BUILD_WALL_CAPACITY) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    payload->weapons_owned_mask = U32_ZERO;
    payload->doors_opened_mask = U32_ZERO;
    payload->room_lights_mask = U32_ZERO;
    payload->player_pos = game->player.position;
    payload->player_yaw = game->player.yaw_degrees;
    payload->player_pitch = game->player.pitch_degrees;
    payload->stance = game->player.stance;
    payload->active_weapon_slot = game->weapons.active_slot;
    memcpy(payload->throwable_inventory, game->throwables.inventory, sizeof(payload->throwable_inventory));
    payload->wave_spawned_mask = game->wave_spawned_mask;
    payload->active_room_index = game->hospital.active_room_index;
    payload->flashlight_enabled = game->flashlight_enabled;
    payload->equipment = game->equipment;
    capture_walls(&game->build_walls, &payload->build_walls);
    payload->weapon_pickups = game->weapon_pickups;
    payload->binoculars = game->binoculars;
    payload->monster_count = game->monster_count;
    memcpy(payload->monsters, game->monsters, sizeof(payload->monsters));
    payload->objectives = game->progression.objectives;
    payload->objectives.allocator = NULL;
    payload->tutorials = game->progression.tutorials;
    for (uint32_t w = U32_ZERO; w < FPS_WEAPON_COUNT; ++w) {
        payload->weapon_mags[w] = game->weapons.slots[w].current_mag;
        payload->weapon_ammo[w] = game->weapons.slots[w].reserve_ammo;
        if (game->weapons.slots[w].is_unlocked) {
            payload->weapons_owned_mask |= (U32_ONE << w);
        }
    }
    for (uint32_t d = U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; ++d) {
        if (game->hospital.doors[d].is_open) {
            payload->doors_opened_mask |= (U32_ONE << d);
        }
    }
    for (uint32_t r = U32_ZERO; r < FPS_ROOM_LIGHT_COUNT; ++r) {
        if (game->room_lights.is_broken[r]) { payload->room_lights_mask |= (U32_ONE << (r + FPS_ROOM_LIGHT_COUNT)); }
        if (fps_room_light_is_lit(&game->room_lights, r)) {
            payload->room_lights_mask |= (U32_ONE << r);
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_save_slot_state_restore(FpsGame *game, const FpsSaveSlotPayload *payload)
{
    if (game == NULL || payload == NULL || payload->build_walls.active_count > FPS_BUILD_WALL_CAPACITY) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    game->player.position = payload->player_pos;
    game->player.yaw_degrees = payload->player_yaw;
    game->player.pitch_degrees = payload->player_pitch;
    game->player.stance = payload->stance;
    game->player.health = (uint32_t)payload->meta.player_hp;
    game->player.armor = (uint32_t)payload->meta.player_armor;
    game->player.cash = payload->meta.player_cash;
    game->kill_count = payload->meta.kill_count;
    game->score = payload->meta.score;
    game->elapsed_seconds = (float)payload->meta.playtime_seconds;
    game->weapons.active_slot = payload->active_weapon_slot < FPS_WEAPON_COUNT ? payload->active_weapon_slot : U32_ZERO;
    memcpy(game->throwables.inventory, payload->throwable_inventory, sizeof(game->throwables.inventory));
    game->wave_spawned_mask = payload->wave_spawned_mask;
    game->hospital.active_room_index = payload->active_room_index < FPS_HOSPITAL_ROOM_COUNT ? payload->active_room_index : U32_ZERO;
    game->flashlight_enabled = payload->flashlight_enabled;
    game->equipment = payload->equipment;
    restore_walls(&payload->build_walls, &game->build_walls);
    game->weapon_pickups = payload->weapon_pickups;
    game->binoculars = payload->binoculars;
    game->monster_count = payload->monster_count <= FPS_MONSTER_MAX_COUNT ? payload->monster_count : FPS_MONSTER_MAX_COUNT;
    memcpy(game->monsters, payload->monsters, sizeof(game->monsters));
    game->progression.objectives = payload->objectives;
    game->progression.objectives.allocator = game->allocator;
    game->progression.tutorials = payload->tutorials;
    for (uint32_t w = U32_ZERO; w < FPS_WEAPON_COUNT; ++w) {
        game->weapons.slots[w].current_mag = payload->weapon_mags[w];
        game->weapons.slots[w].reserve_ammo = payload->weapon_ammo[w];
        game->weapons.slots[w].is_unlocked = ((payload->weapons_owned_mask & (U32_ONE << w)) != U32_ZERO);
    }
    for (uint32_t d = U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; ++d) {
        bool open = ((payload->doors_opened_mask & (U32_ONE << d)) != U32_ZERO);
        game->hospital.doors[d].is_open = open;
        game->hospital.doors[d].current_angle_deg = open ? game->hospital.doors[d].open_angle_deg : FPS_F32_ZERO;
    }
    game->hospital.nav_revision += U32_ONE;
    for (uint32_t r = U32_ZERO; r < FPS_ROOM_LIGHT_COUNT; ++r) {
        game->room_lights.is_broken[r] = (payload->room_lights_mask & (U32_ONE << (r + FPS_ROOM_LIGHT_COUNT))) != U32_ZERO;
        bool lit = ((payload->room_lights_mask & (U32_ONE << r)) != U32_ZERO);
        engine_result_ignore(fps_room_light_set(&game->room_lights, r, lit));
    }
    return ENGINE_RESULT_OK;
}
