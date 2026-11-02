#include "game/fps_game.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_game_defs.h"
#include "game/fps_combat.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_hospital_motion.h"
#include "game/fps_monster_world.h"
#include "math/scalar_ops.h"
#include "memory/memory_defs.h"

static void queue_audio_event(FpsGame *game, uint32_t ev)
{
    if (ev == FPS_AUDIO_EVENT_NONE || game->queued_audio_count >= FPS_AUDIO_EVENT_COUNT) {
        return;
    }
    game->queued_audio_events[game->queued_audio_count] = ev;
    game->queued_audio_count += FPS_SZ_ONE;
}

EngineResult fps_game_create(Allocator *allocator, FpsGame **out_game)
{
    if (allocator == NULL || out_game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_game = NULL;
    FpsGame *game = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(FpsGame), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&game);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    game->allocator = allocator;
    res = fps_game_restart(game);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(fps_game_destroy(game));
        return res;
    }
    *out_game = game;
    return ENGINE_RESULT_OK;
}

EngineResult fps_game_destroy(FpsGame *game)
{
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *allocator = game->allocator;
    return allocator_free(allocator, game, sizeof(FpsGame));
}

EngineResult fps_game_restart(FpsGame *game)
{
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    game->monster_count = FPS_U32_ZERO;
    game->kill_count = FPS_U32_ZERO;
    game->score = FPS_U32_ZERO;
    game->elapsed_seconds = FPS_F32_ZERO;
    game->is_game_over = false;
    game->is_victory = false;
    game->is_paused = false;
    game->queued_audio_count = FPS_SZ_ZERO;

    if (game->has_level_hospital) { game->hospital = game->level_hospital; }
    else { engine_result_ignore(fps_hospital_init(&game->hospital)); }
    Vec3 spawn_pos = {0};
    engine_result_ignore(fps_hospital_get_spawn_position(&game->hospital, &spawn_pos));
    engine_result_ignore(fps_player_init(&game->player, spawn_pos));
    engine_result_ignore(fps_weapon_inventory_init(&game->weapons));
    engine_result_ignore(fps_equipment_init(&game->equipment));
    return fps_game_spawn_monsters(game);
}

EngineResult fps_game_spawn_monsters(FpsGame *game)
{
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t total = FPS_U32_ZERO;
    for (uint32_t room = FPS_U32_ONE; room < FPS_HOSPITAL_ROOM_COUNT; room += FPS_U32_ONE) {
        if (game->hospital.rooms[room].monster_spawn_count > FPS_MONSTER_MAX_COUNT - total) {
            return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
        }
        total += game->hospital.rooms[room].monster_spawn_count;
    }
    game->monster_count = FPS_U32_ZERO;
    for (uint32_t r = FPS_U32_ONE; r < FPS_HOSPITAL_ROOM_COUNT; r += FPS_U32_ONE) {
        const FpsHospitalRoom *room = &game->hospital.rooms[r];
        uint32_t to_spawn = room->monster_spawn_count;
        if (to_spawn == FPS_U32_ZERO) { continue; }
        uint32_t columns = (uint32_t)ceilf(sqrtf((float)to_spawn));
        uint32_t rows = (to_spawn + columns - FPS_U32_ONE) / columns;
        float spacing_x = math_min_f32(FPS_SPAWN_OFFSET_X, room->extents.x * FPS_F32_TWO / (float)(columns + FPS_U32_ONE));
        float spacing_z = math_min_f32(FPS_SPAWN_OFFSET_Z * FPS_F32_TWO, room->extents.z * FPS_F32_TWO / (float)(rows + FPS_U32_ONE));
        for (uint32_t m = FPS_U32_ZERO; m < to_spawn && game->monster_count < FPS_MONSTER_MAX_COUNT; m += FPS_U32_ONE) {
            uint32_t idx = game->monster_count;
            Vec3 pos = room->center;
            pos.x += ((float)(m % columns) - (float)(columns - FPS_U32_ONE) * FPS_F32_HALF) * spacing_x;
            pos.z += ((float)(m / columns) - (float)(rows - FPS_U32_ONE) * FPS_F32_HALF) * spacing_z;
            EngineResult status = fps_hospital_check_wall_collision(&game->hospital, pos, FPS_F32_HALF, &pos);
            if (status != ENGINE_RESULT_OK) { return status; }
            uint32_t kind = (r == FPS_U32_FOUR || r == (FPS_HOSPITAL_ROOM_COUNT - FPS_U32_ONE)) ?
                FPS_MONSTER_TANK : ((m % FPS_U32_TWO == FPS_U32_ONE) ? FPS_MONSTER_CRAWLER : FPS_MONSTER_ZOMBIE);
            status = fps_monster_init(&game->monsters[idx], kind, pos, FPS_MONSTER_PATROL_RADIUS_DEFAULT);
            if (status != ENGINE_RESULT_OK) { return status; }
            game->monster_count += FPS_U32_ONE;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_game_update(
    FpsGame *game,
    float move_fwd,
    float move_str,
    float look_yaw,
    float look_pitch,
    bool sprint,
    bool jump,
    bool fire,
    bool reload,
    uint32_t switch_slot,
    float delta_time)
{
    if (game == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO ||
        !isfinite(move_fwd) || !isfinite(move_str) || !isfinite(look_yaw) || !isfinite(look_pitch)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (game->is_game_over || game->is_victory || game->is_paused) {
        return ENGINE_RESULT_OK;
    }
    game->elapsed_seconds += delta_time;

    if (switch_slot < FPS_WEAPON_COUNT && switch_slot != game->weapons.active_slot) {
        uint32_t sw_audio = FPS_AUDIO_EVENT_NONE;
        if (fps_weapon_switch_slot(&game->weapons, switch_slot, &sw_audio) == ENGINE_RESULT_OK) {
            queue_audio_event(game, sw_audio);
        }
    }

    engine_result_ignore(fps_player_update_look(&game->player, look_yaw, look_pitch));

    uint32_t move_audio = FPS_AUDIO_EVENT_NONE;
    Vec3 previous_position = game->player.position;
    engine_result_ignore(fps_player_update_movement(&game->player, move_fwd, move_str, sprint, jump, delta_time, &move_audio));
    queue_audio_event(game, move_audio);

    Vec3 corrected = {0};
    EngineResult collision_status = fps_hospital_resolve_movement(&game->hospital, previous_position, game->player.position, FPS_F32_HALF, &corrected);
    if (collision_status != ENGINE_RESULT_OK) { return collision_status; }
    game->player.position = corrected;

    if (reload) {
        uint32_t rel_audio = FPS_AUDIO_EVENT_NONE;
        if (fps_weapon_reload(&game->weapons, &rel_audio) == ENGINE_RESULT_OK) {
            queue_audio_event(game, rel_audio);
        }
    }

    if (fire) {
        FpsCombatHit hit = {0};
        EngineResult trace_status = fps_combat_trace(game, &hit);
        if (trace_status != ENGINE_RESULT_OK) {
            return trace_status;
        }
        float best_dist = hit.distance;
        int32_t target_idx = hit.monster_index;
        bool is_backstab = hit.is_backstab;
        uint32_t dmg = FPS_U32_ZERO;
        uint32_t fire_audio = FPS_AUDIO_EVENT_NONE;
        bool did_backstab = false;
        engine_result_ignore(fps_weapon_fire(&game->weapons, best_dist, is_backstab, &dmg, &fire_audio, &did_backstab));
        queue_audio_event(game, fire_audio);

        if (target_idx >= FPS_I32_ZERO && dmg > FPS_U32_ZERO) {
            FpsMonster *target = &game->monsters[(uint32_t)target_idx];
            uint32_t hurt_audio = FPS_AUDIO_EVENT_NONE;
            engine_result_ignore(fps_monster_apply_damage(target, dmg, &hurt_audio));
            queue_audio_event(game, hurt_audio);

            if (!target->is_active) {
                game->kill_count += FPS_U32_ONE;
                if (target->monster_kind == FPS_MONSTER_TANK) {
                    game->score += FPS_SCORE_KILL_TANK;
                } else if (did_backstab) {
                    game->score += FPS_SCORE_KILL_BACKSTAB;
                } else {
                    game->score += FPS_SCORE_KILL_NORMAL;
                }
            }
        }
    }

    engine_result_ignore(fps_weapon_update(&game->weapons, delta_time));

    uint32_t total_defense = FPS_U32_ZERO;
    engine_result_ignore(fps_equipment_get_total_defense(&game->equipment, &total_defense));

    uint32_t active_count = FPS_U32_ZERO;
    bool outer_rooms_cleared = true;
    for (uint32_t room = FPS_U32_ZERO; room < FPS_HOSPITAL_ROOM_COUNT; room += FPS_U32_ONE) {
        game->hospital.rooms[room].is_cleared = true;
    }
    for (uint32_t m = FPS_U32_ZERO; m < game->monster_count; m += FPS_U32_ONE) {
        FpsMonster *mon = &game->monsters[m];
        if (!mon->is_active) {
            continue;
        }
        active_count += FPS_U32_ONE;
        uint32_t home_room = FPS_U32_ZERO;
        engine_result_ignore(fps_hospital_get_room_by_position(&game->hospital, mon->patrol_origin, &home_room));
        game->hospital.rooms[home_room].is_cleared = false;
        if (home_room != FPS_HOSPITAL_ROOM_COUNT - FPS_U32_ONE) { outer_rooms_cleared = false; }
        uint32_t m_audio = FPS_AUDIO_EVENT_NONE;
        uint32_t m_dmg = FPS_U32_ZERO;
        EngineResult monster_status = fps_monster_step_world(mon, &game->hospital, &game->player, delta_time, &m_audio, &m_dmg);
        if (monster_status != ENGINE_RESULT_OK) { return monster_status; }
        queue_audio_event(game, m_audio);

        if (m_dmg > FPS_U32_ZERO) {
            uint32_t taken = FPS_U32_ZERO;
            engine_result_ignore(fps_player_apply_damage(&game->player, m_dmg, total_defense, &taken));
            if (game->player.health == FPS_U32_ZERO) {
                game->is_game_over = true;
            }
        }
    }

    if (outer_rooms_cleared) { game->hospital.doors[FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE].is_locked = false; }
    engine_result_ignore(fps_hospital_get_room_by_position(&game->hospital, game->player.position, &game->hospital.active_room_index));
    if (active_count == FPS_U32_ZERO && game->monster_count > FPS_U32_ZERO) {
        game->is_victory = true;
    }

    return ENGINE_RESULT_OK;
}

EngineResult fps_game_poll_audio_events(
    FpsGame *game,
    uint32_t *out_events,
    size_t max_events,
    size_t *out_count)
{
    if (game == NULL || out_events == NULL || out_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t count = (game->queued_audio_count < max_events) ? game->queued_audio_count : max_events;
    for (size_t i = FPS_SZ_ZERO; i < count; i += FPS_SZ_ONE) {
        out_events[i] = game->queued_audio_events[i];
    }
    *out_count = count;
    size_t remaining = game->queued_audio_count - count;
    memmove(game->queued_audio_events, game->queued_audio_events + count, remaining * sizeof(*out_events));
    game->queued_audio_count = remaining;
    return ENGINE_RESULT_OK;
}
