#include "game/fps_monster_simulation.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_game_defs.h"
#include "game/fps_monster_world.h"
#include "game/fps_monster_defs.h"
#include "game/fps_monster_spawn.h"
#include "game/fps_hospital_props.h"
#include "game/fps_training_target.h"
#include "game/fps_interaction_state.h"
#include "game/fps_scare_director.h"
#include "game/fps_monster_scaling.h"
static bool valid_step(const FpsGame *game, float delta_time)
{
    return game != NULL && game->monster_count <= FPS_MONSTER_MAX_COUNT && isfinite(delta_time) && delta_time > FPS_F32_ZERO;
}
static EngineResult advance_death(FpsMonster *monster, float delta_time)
{
    if (monster->is_active || monster->ai_state != FPS_AI_STATE_DEAD || monster->health != U32_ZERO) { return ENGINE_RESULT_OK; }
    bool unused_damage = false;
    bool unused_score = false;
    return fps_monster_anim_update(&monster->anim_ctrl, FPS_AI_STATE_DEAD, delta_time, false, &unused_damage, &unused_score);
}
EngineResult fps_monster_simulation_finish_deaths(FpsGame *game, float delta_time)
{
    if (!valid_step(game, delta_time)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    for (uint32_t index = U32_ZERO; index < game->monster_count; index += U32_ONE) {
        EngineResult status = advance_death(&game->monsters[index], delta_time);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}
typedef struct FpsMonsterStep {
    FpsGame *game;
    uint32_t defense;
    float delta_time;
    FpsFeedbackWriter *feedback;
    uint32_t *path_budget;
} FpsMonsterStep;

static uint32_t sum_obstacle_health(const FpsGame *game)
{
    uint32_t total = FPS_U32_ZERO;
    for (uint32_t i = FPS_U32_ZERO; i < FPS_BUILD_WALL_CAPACITY; i += FPS_U32_ONE) {
        if (game->build_walls.walls[i].is_active) { total += game->build_walls.walls[i].health; }
    }
    for (uint32_t i = FPS_U32_ZERO; i < game->hospital.prop_instance_count; i += FPS_U32_ONE) {
        const FpsHospitalPropInstance *inst = &game->hospital.prop_instances[i];
        if (inst->is_breakable && !inst->is_despawned) { total += inst->health; }
    }
    return total;
}

static EngineResult step_monster(const FpsMonsterStep *step, FpsMonster *monster)
{
    uint32_t event = FPS_AUDIO_EVENT_NONE;
    uint32_t damage = FPS_U32_ZERO;
    FpsGame *game = step->game;
    FpsFeedbackWriter *feedback = step->feedback;
    monster->nav_path.query_permitted = *step->path_budget > U32_ZERO;
    monster->nav_path.query_used = false;
    uint32_t player_room = U32_ZERO;
    float orig_detect = monster->detection_radius;
    float orig_speed = monster->move_speed;
    uint32_t orig_damage = monster->damage;
    bool in_dark = fps_hospital_get_room_by_position(&game->hospital, game->player.position, &player_room) == ENGINE_RESULT_OK &&
        !fps_room_light_is_lit(&game->room_lights, player_room) && !game->flashlight_enabled;
    engine_result_ignore(fps_ai_perception_set_darkness(&monster->perception, in_dark));
    engine_result_ignore(fps_ai_perception_set_frenzy(&monster->perception, fps_noise_field_is_frenzy(&game->noise_field)));
    if (in_dark) {
        monster->detection_radius = orig_detect * FPS_F32_HALF;
    }
    if (fps_throwables_is_line_in_smoke(&game->throwables, monster->position, game->player.position)) {
        monster->detection_radius = orig_detect * FPS_MONSTER_SMOKE_DETECT_MULT;
    }
    monster->move_speed = orig_speed * fps_ai_perception_get_speed_multiplier(&monster->perception);
    monster->damage = (uint32_t)((float)orig_damage * fps_ai_perception_get_damage_multiplier(&monster->perception));
    EngineResult status = fps_monster_step_world_walls(
        monster, &game->hospital, &game->build_walls, &game->player, step->delta_time, &event, &damage);
    monster->detection_radius = orig_detect;
    monster->move_speed = orig_speed;
    if (status != ENGINE_RESULT_OK) {
        monster->damage = orig_damage;
        return status;
    }
    engine_result_ignore(fps_build_wall_resolve_collision(&game->build_walls, monster->position, FPS_F32_HALF, &monster->position));
    if ((monster->ai_state == FPS_AI_STATE_CHASE || monster->ai_state == FPS_AI_STATE_ATTACK) &&
        monster->attack_timer <= FPS_F32_ZERO) {
        uint32_t hp_before = sum_obstacle_health(game);
        uint32_t destroyed_props = FPS_U32_ZERO;
        uint32_t destroyed_walls = FPS_U32_ZERO;
        if (monster->monster_kind >= FPS_MONSTER_TANK) {
            engine_result_ignore(fps_hospital_damage_props_in_radius(
                &game->hospital, monster->position, FPS_REED_WALL_MONSTER_BREACH_RADIUS, monster->damage, &destroyed_props));
        }
        engine_result_ignore(fps_build_wall_damage_in_radius(
            &game->build_walls, monster->position, FPS_REED_WALL_MONSTER_BREACH_RADIUS, monster->damage, &destroyed_walls));
        if (destroyed_walls > FPS_U32_ZERO) {
            game->hospital.nav_revision += FPS_U32_ONE;
        }
        if (sum_obstacle_health(game) < hp_before) {
            monster->attack_timer = monster->attack_cooldown;
        }
    }
    monster->damage = orig_damage;
    if (monster->nav_path.query_used && *step->path_budget > U32_ZERO) { *step->path_budget -= U32_ONE; }
    status = fps_feedback_emit_audio(feedback, event, monster->position);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (damage > FPS_U32_ZERO) {
        uint32_t taken = FPS_U32_ZERO;
        status = fps_player_apply_damage(&game->player, damage, step->defense, &taken);
        if (taken > FPS_U32_ZERO) {
            engine_result_ignore(fps_progression_record_damage_taken(&game->progression, (float)taken));
            game->scare_director.flinch_timer = FPS_MONSTER_HIT_FLINCH_DURATION + step->delta_time;
            game->scare_director.flinch_pitch = FPS_MONSTER_HIT_FLINCH_PITCH;
            game->scare_director.flinch_yaw = (monster->position.x >= game->player.position.x) ?
                -FPS_MONSTER_HIT_FLINCH_YAW : FPS_MONSTER_HIT_FLINCH_YAW;
            if (game->scare_director.vignette_alpha < FPS_MONSTER_HIT_VIGNETTE_ALPHA) {
                game->scare_director.vignette_alpha = FPS_MONSTER_HIT_VIGNETTE_ALPHA;
            }
            engine_result_ignore(fps_player_update_look(
                &game->player, game->scare_director.flinch_yaw * FPS_F32_HALF, FPS_MONSTER_HIT_CAMERA_KICK_PITCH));
        }
        if (game->player.health == FPS_U32_ZERO) {
            game->is_game_over = true;
            fps_gurney_interaction_release(&game->interaction.gurney, &game->player, &game->hospital, false);
            fps_action_arbiter_cancel_all(&game->interaction, &game->weapons, true);
        }
    }
    return status;
}

static FpsMonster *acquire_wave_slot(FpsGame *game, bool *out_append)
{
    if (game->monster_count < FPS_MONSTER_MAX_COUNT) {
        *out_append = true;
        return &game->monsters[game->monster_count];
    }
    for (uint32_t i = FPS_U32_ZERO; i < FPS_MONSTER_MAX_COUNT; i += FPS_U32_ONE) {
        FpsMonster *m = &game->monsters[i];
        if (!m->is_active && m->role != FPS_MONSTER_ROLE_TRAINING &&
            (m->anim_ctrl.anim_state != FPS_MONSTER_ANIM_STATE_DEATH ||
             m->anim_ctrl.anim_time >= m->anim_ctrl.death_duration)) {
            *out_append = false;
            return m;
        }
    }
    return NULL;
}

static bool spawn_wave_unit(FpsGame *game, uint32_t kind, Vec3 pos, uint32_t wave_idx)
{
    bool append = false;
    FpsMonster *slot = acquire_wave_slot(game, &append);
    if (slot == NULL) { return false; }
    engine_result_ignore(fps_hospital_check_wall_collision(&game->hospital, pos, FPS_F32_HALF, &pos));
    FpsMonsterSpawnRequest req = {kind, pos, FPS_MONSTER_PATROL_RADIUS_DEFAULT};
    if (fps_monster_spawn(game, slot, &req) != ENGINE_RESULT_OK) { return false; }
    slot->ai_state = FPS_AI_STATE_CHASE;
    slot->health = fps_monster_scaling_scale_health(slot->health, wave_idx);
    slot->max_health = slot->health;
    slot->damage = fps_monster_scaling_scale_damage(slot->damage, wave_idx);
    slot->move_speed = fps_monster_scaling_scale_speed(slot->move_speed, wave_idx);
    if (append) { game->monster_count += FPS_U32_ONE; }
    return true;
}

EngineResult fps_monster_simulation_step(FpsGame *game, float delta_time, FpsFeedbackWriter *feedback)
{
    if (!valid_step(game, delta_time)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    engine_result_ignore(fps_noise_field_update(&game->noise_field, delta_time));
    uint32_t path_budget = game->hospital.navigation.path_queries_per_tick;
    if (path_budget == U32_ZERO || path_budget > FPS_MONSTER_MAX_COUNT) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    uint32_t defense = FPS_U32_ZERO;
    EngineResult status = fps_equipment_get_total_defense(&game->equipment, &defense);
    if (status != ENGINE_RESULT_OK) { return status; }
    uint32_t active_count = FPS_U32_ZERO;
    uint32_t mission_monster_count = FPS_U32_ZERO;
    bool outer_cleared = true;
    for (uint32_t index = FPS_U32_ZERO; index < FPS_HOSPITAL_ROOM_COUNT; index += FPS_U32_ONE) {
        game->hospital.rooms[index].is_cleared = true;
    }
    uint32_t start = game->monster_count > U32_ZERO ? game->nav_query_cursor % game->monster_count : U32_ZERO;
    for (uint32_t offset = U32_ZERO; offset < game->monster_count; offset += U32_ONE) {
        uint32_t index = (start + offset) % game->monster_count;
        FpsMonster *monster = &game->monsters[index];
        if (monster->role == FPS_MONSTER_ROLE_TRAINING) {
            status = fps_training_target_step(monster, delta_time);
            if (status != ENGINE_RESULT_OK) { return status; }
            continue;
        }
        mission_monster_count += FPS_U32_ONE;
        if (!monster->is_active) {
            status = advance_death(monster, delta_time);
            if (status != ENGINE_RESULT_OK) { return status; }
            continue;
        }
        active_count += FPS_U32_ONE;
        uint32_t room = FPS_U32_ZERO;
        status = fps_hospital_get_room_by_position(&game->hospital, monster->patrol_origin, &room);
        if (status != ENGINE_RESULT_OK) { return status; }
        game->hospital.rooms[room].is_cleared = false;
        if (room != FPS_HOSPITAL_ROOM_COUNT - FPS_U32_ONE) { outer_cleared = false; }
        FpsMonsterStep step = {game, defense, delta_time, feedback, &path_budget};
        status = step_monster(&step, monster);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    game->nav_query_cursor = game->monster_count > U32_ZERO ?
        (start + game->hospital.navigation.path_queries_per_tick) % game->monster_count : U32_ZERO;
    status = fps_hospital_get_room_by_position(&game->hospital, game->player.position, &game->hospital.active_room_index);
    uint32_t cur_room = game->hospital.active_room_index;
    uint32_t prev_scares = game->scare_director.scare_count;
    engine_result_ignore(fps_scare_director_step(&game->scare_director, game, delta_time, feedback));
    if (game->scare_director.scare_count > prev_scares) {
        active_count += FPS_U32_ONE;
        game->hospital.rooms[cur_room].is_cleared = false;
        if (cur_room != FPS_HOSPITAL_ROOM_COUNT - FPS_U32_ONE) { outer_cleared = false; }
    }
    uint32_t room_bit = FPS_U32_ONE << cur_room;
    if (game->waves_enabled && cur_room >= FPS_U32_ONE && cur_room < FPS_HOSPITAL_ROOM_COUNT &&
        game->hospital.rooms[cur_room].is_cleared && (game->wave_spawned_mask & room_bit) == FPS_U32_ZERO) {
        uint32_t wave_kind = (cur_room % FPS_U32_TWO == FPS_U32_ZERO) ? FPS_MONSTER_GOLEM :
            ((cur_room % FPS_U32_THREE == FPS_U32_ZERO) ? FPS_MONSTER_BRUTE : FPS_MONSTER_MUTANT);
        Vec3 spawn_pos = game->hospital.rooms[cur_room].center;
        uint32_t prev_wave = game->current_wave;
        if (spawn_wave_unit(game, wave_kind, spawn_pos, prev_wave)) {
            game->current_wave += FPS_U32_ONE;
            game->wave_spawned_mask |= room_bit;
            game->hospital.rooms[cur_room].is_cleared = false;
            active_count += FPS_U32_ONE;
            if (cur_room != FPS_HOSPITAL_ROOM_COUNT - FPS_U32_ONE) { outer_cleared = false; }
            if (prev_wave >= FPS_U32_TWO) {
                Vec3 escort_pos = vec3_create(spawn_pos.x + FPS_WAVE_ESCORT_OFFSET, spawn_pos.y, spawn_pos.z - FPS_WAVE_ESCORT_OFFSET);
                uint32_t escort_kind = (cur_room % FPS_U32_TWO == FPS_U32_ZERO) ? FPS_MONSTER_CRAWLER : FPS_MONSTER_MUTANT;
                if (spawn_wave_unit(game, escort_kind, escort_pos, prev_wave)) { active_count += FPS_U32_ONE; }
            }
        }
    }
    if (outer_cleared) { game->hospital.doors[FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE].is_locked = false; }
    if (active_count == FPS_U32_ZERO && mission_monster_count > FPS_U32_ZERO) { game->is_victory = true; }
    return status;
}
