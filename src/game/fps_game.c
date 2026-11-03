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

static EngineResult step_fire(FpsGame *game)
{
    FpsCombatHit hit = {0};
    EngineResult trace_status = fps_combat_trace(game, &hit);
    if (trace_status != ENGINE_RESULT_OK) {
        return trace_status;
    }
    float best_dist = hit.distance;
    int32_t target_idx = hit.monster_index;
    bool is_backstab = hit.is_backstab;
    FpsWeaponFireRequest request = {best_dist, is_backstab};
    FpsWeaponFireResult fired = {0};
    EngineResult fire_status = fps_weapon_fire(&game->weapons, &request, &fired);
    if (fire_status != ENGINE_RESULT_OK) { return fire_status; }
    uint32_t dmg = fired.damage;
    uint32_t fire_audio = fired.audio_event;
    bool did_backstab = fired.is_backstab;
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
    return ENGINE_RESULT_OK;
}

static EngineResult step_player(FpsGame *game, const FpsGameInput *input, float delta_time)
{
    EngineResult status = fps_player_update_look(&game->player, input->look_yaw_degrees, input->look_pitch_degrees);
    uint32_t event = FPS_AUDIO_EVENT_NONE;
    Vec3 previous = game->player.position;
    if (status == ENGINE_RESULT_OK) {
        status = fps_player_update_movement(&game->player, input->move_forward, input->move_strafe,
            input->sprint, input->jump, delta_time, &event);
    }
    if (status != ENGINE_RESULT_OK) { return status; }
    queue_audio_event(game, event);
    return fps_hospital_resolve_movement(&game->hospital, previous, game->player.position, FPS_F32_HALF, &game->player.position);
}

static EngineResult step_weapons(FpsGame *game, const FpsGameInput *input, float delta_time)
{
    uint32_t event = FPS_AUDIO_EVENT_NONE;
    EngineResult status = ENGINE_RESULT_OK;
    if (input->switch_slot < FPS_WEAPON_COUNT && input->switch_slot != game->weapons.active_slot) {
        status = fps_weapon_switch_slot(&game->weapons, input->switch_slot, &event);
        queue_audio_event(game, event);
    }
    if (status == ENGINE_RESULT_OK && input->reload) {
        status = fps_weapon_reload(&game->weapons, &event);
        queue_audio_event(game, event);
    }
    if (status == ENGINE_RESULT_OK && input->fire) { status = step_fire(game); }
    if (status == ENGINE_RESULT_OK) { status = fps_weapon_update(&game->weapons, delta_time); }
    return status;
}

static EngineResult step_monster(FpsGame *game, FpsMonster *monster, uint32_t defense, float delta_time)
{
    uint32_t event = FPS_AUDIO_EVENT_NONE;
    uint32_t damage = FPS_U32_ZERO;
    EngineResult status = fps_monster_step_world(monster, &game->hospital, &game->player, delta_time, &event, &damage);
    if (status != ENGINE_RESULT_OK) { return status; }
    queue_audio_event(game, event);
    if (damage > FPS_U32_ZERO) {
        uint32_t taken = FPS_U32_ZERO;
        status = fps_player_apply_damage(&game->player, damage, defense, &taken);
        if (game->player.health == FPS_U32_ZERO) { game->is_game_over = true; }
    }
    return status;
}

static EngineResult step_monsters(FpsGame *game, float delta_time)
{
    uint32_t defense = FPS_U32_ZERO;
    EngineResult status = fps_equipment_get_total_defense(&game->equipment, &defense);
    if (status != ENGINE_RESULT_OK) { return status; }
    uint32_t active_count = FPS_U32_ZERO;
    bool outer_cleared = true;
    for (uint32_t index = FPS_U32_ZERO; index < FPS_HOSPITAL_ROOM_COUNT; index += FPS_U32_ONE) {
        game->hospital.rooms[index].is_cleared = true;
    }
    for (uint32_t index = FPS_U32_ZERO; index < game->monster_count; index += FPS_U32_ONE) {
        FpsMonster *monster = &game->monsters[index];
        if (!monster->is_active) { continue; }
        active_count += FPS_U32_ONE;
        uint32_t room = FPS_U32_ZERO;
        status = fps_hospital_get_room_by_position(&game->hospital, monster->patrol_origin, &room);
        if (status != ENGINE_RESULT_OK) { return status; }
        game->hospital.rooms[room].is_cleared = false;
        if (room != FPS_HOSPITAL_ROOM_COUNT - FPS_U32_ONE) { outer_cleared = false; }
        status = step_monster(game, monster, defense, delta_time);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    if (outer_cleared) { game->hospital.doors[FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE].is_locked = false; }
    status = fps_hospital_get_room_by_position(&game->hospital, game->player.position, &game->hospital.active_room_index);
    if (active_count == FPS_U32_ZERO && game->monster_count > FPS_U32_ZERO) { game->is_victory = true; }
    return status;
}

EngineResult fps_game_update(FpsGame *game, const FpsGameInput *input, float delta_time)
{
    if (game == NULL || input == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO ||
        !isfinite(input->move_forward) || !isfinite(input->move_strafe) || !isfinite(input->look_yaw_degrees) ||
        !isfinite(input->look_pitch_degrees) || game->monster_count > FPS_MONSTER_MAX_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (game->is_game_over || game->is_victory || game->is_paused) { return ENGINE_RESULT_OK; }
    game->elapsed_seconds += delta_time;
    EngineResult status = step_player(game, input, delta_time);
    if (status == ENGINE_RESULT_OK) { status = step_weapons(game, input, delta_time); }
    if (status == ENGINE_RESULT_OK) { status = step_monsters(game, delta_time); }
    return status;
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
