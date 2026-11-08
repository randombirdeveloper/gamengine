#include "game/fps_scare_director.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_game.h"
#include "game/fps_hospital_motion.h"
#include "game/fps_monster_defs.h"
#include "game/fps_monster_spawn.h"
#include "math/scalar_ops.h"

static uint32_t next_rng(uint32_t *state)
{
    *state = (*state * FPS_SCARE_RNG_MULTIPLIER) + FPS_SCARE_RNG_INCREMENT;
    return (*state >> FPS_SCARE_RNG_SHIFT) & FPS_SCARE_RNG_MASK;
}

EngineResult fps_scare_director_init(FpsScareDirector *director, uint32_t initial_seed, bool reduced_scares)
{
    if (director == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memset(director, BYTE_ZERO, sizeof(*director));
    director->state = FPS_SCARE_STATE_IDLE;
    director->rng_state = initial_seed != U32_ZERO ? initial_seed : FPS_SCARE_DEFAULT_SEED;
    director->reduced_scares = reduced_scares;
    return ENGINE_RESULT_OK;
}

EngineResult fps_scare_director_set_reduced(FpsScareDirector *director, bool reduced)
{
    if (director == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    director->reduced_scares = reduced;
    return ENGINE_RESULT_OK;
}

EngineResult fps_scare_director_compute_behind_position(
    const FpsPlayer *player,
    const FpsHospital *hospital,
    float distance,
    Vec3 *out_position,
    float *out_yaw)
{
    if (player == NULL || hospital == NULL || out_position == NULL || out_yaw == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float rad = math_deg_to_rad_f32(player->yaw_degrees);
    float fwd_x = sinf(rad), fwd_z = cosf(rad);
    float right_x = fwd_z, right_z = -fwd_x;
    float dist = distance > FPS_F32_ZERO ? distance : FPS_SCARE_BEHIND_DISTANCE;
    float alt = dist * FPS_SCARE_ALT_DIST_SCALE, diag = dist * FPS_SCARE_DIAG_SCALE;
    const float ox[FPS_SCARE_CANDIDATE_COUNT] = {
        -fwd_x * dist, -fwd_x * alt, (-fwd_x + right_x) * diag,
        (-fwd_x - right_x) * diag, right_x * dist, -right_x * dist
    };
    const float oz[FPS_SCARE_CANDIDATE_COUNT] = {
        -fwd_z * dist, -fwd_z * alt, (-fwd_z + right_z) * diag,
        (-fwd_z - right_z) * diag, right_z * dist, -right_z * dist
    };
    for (uint32_t i = U32_ZERO; i < FPS_SCARE_CANDIDATE_COUNT; i += U32_ONE) {
        Vec3 cand = vec3_create(player->position.x + ox[i], player->position.y, player->position.z + oz[i]);
        Vec3 corr = cand;
        if (fps_hospital_resolve_movement(hospital, player->position, cand, FPS_SCARE_WALL_RADIUS, &corr) != ENGINE_RESULT_OK) {
            continue;
        }
        float dx = player->position.x - corr.x, dz = player->position.z - corr.z;
        if (sqrtf(dx * dx + dz * dz) >= FPS_SCARE_MIN_CLEARANCE) {
            *out_position = corr;
            *out_yaw = math_rad_to_deg_f32(atan2f(dx, dz));
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

static bool can_recycle_monster_slot(const FpsMonster *monster)
{
    return !monster->is_active && monster->role != FPS_MONSTER_ROLE_TRAINING &&
        monster->max_health > U32_ZERO &&
        (monster->anim_ctrl.anim_state != FPS_MONSTER_ANIM_STATE_DEATH ||
         monster->anim_ctrl.anim_time >= monster->anim_ctrl.death_duration);
}

static bool find_scare_spawn_slot(const FpsGame *game, uint32_t *out_index, bool *out_append)
{
    if (game->monster_count < FPS_MONSTER_MAX_COUNT) {
        *out_index = game->monster_count;
        *out_append = true;
        return true;
    }
    for (uint32_t i = U32_ZERO; i < FPS_MONSTER_MAX_COUNT; i += U32_ONE) {
        if (can_recycle_monster_slot(&game->monsters[i])) {
            *out_index = i;
            *out_append = false;
            return true;
        }
    }
    return false;
}

bool fps_scare_director_is_eligible(
    const FpsScareDirector *director,
    const FpsGame *game)
{
    if (director == NULL || game == NULL || director->reduced_scares) {
        return false;
    }
    if (game->is_paused || game->is_game_over || game->is_victory) {
        return false;
    }
    uint32_t health_threshold = (game->player.max_health * FPS_SCARE_HEALTH_THRESHOLD_PERCENT) / FPS_SCARE_PERCENT_BASE;
    if (game->player.health <= health_threshold) {
        return false;
    }
    uint32_t slot_idx = U32_ZERO;
    bool append = false;
    if (!find_scare_spawn_slot(game, &slot_idx, &append)) {
        return false;
    }
    if (!game->player.is_moving) {
        return false;
    }
    for (uint32_t i = U32_ZERO; i < game->monster_count; i += U32_ONE) {
        const FpsMonster *monster = &game->monsters[i];
        if (!monster->is_active) {
            continue;
        }
        float dist = vec3_distance(monster->position, game->player.position);
        if (dist < FPS_SCARE_COMBAT_SAFE_DISTANCE) {
            return false;
        }
    }
    return true;
}

static void update_flinch(FpsScareDirector *director, float delta_time)
{
    if (director->flinch_timer > FPS_F32_ZERO) {
        float prev_timer = director->flinch_timer;
        director->flinch_timer -= delta_time;
        if (director->flinch_timer <= FPS_F32_ZERO) {
            director->flinch_timer = FPS_F32_ZERO;
            director->flinch_pitch = FPS_F32_ZERO;
            director->flinch_yaw = FPS_F32_ZERO;
            director->vignette_alpha = FPS_F32_ZERO;
        } else {
            float blend = director->flinch_timer / prev_timer;
            director->flinch_pitch *= blend;
            director->flinch_yaw *= blend;
            director->vignette_alpha *= blend;
        }
    }
}

EngineResult fps_scare_director_trigger_manual(
    FpsScareDirector *director,
    FpsGame *game,
    uint32_t scare_kind,
    FpsScareEvent *out_event)
{
    uint32_t slot_index = U32_ZERO;
    bool append_slot = false;
    if (director == NULL || game == NULL || !find_scare_spawn_slot(game, &slot_index, &append_slot)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 spawn_pos = {0};
    float spawn_yaw = FPS_F32_ZERO;
    EngineResult status = fps_scare_director_compute_behind_position(
        &game->player, &game->hospital, FPS_SCARE_BEHIND_DISTANCE, &spawn_pos, &spawn_yaw);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    uint32_t monster_kind = (scare_kind == FPS_SCARE_KIND_LIGHT_CUT) ? FPS_MONSTER_MUTANT :
        ((scare_kind == FPS_SCARE_KIND_DOOR_SLAM) ? FPS_MONSTER_ZOMBIE : FPS_MONSTER_CRAWLER);
    FpsMonsterSpawnRequest req = {
        .kind = monster_kind,
        .position = spawn_pos,
        .patrol_radius = FPS_F32_ONE
    };
    FpsMonster *monster = &game->monsters[slot_index];
    status = fps_monster_spawn(game, monster, &req);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    monster->ai_state = FPS_AI_STATE_CHASE;
    monster->anim_ctrl.anim_state = FPS_MONSTER_ANIM_STATE_CHASE;
    monster->yaw_degrees = spawn_yaw;
    monster->damage = FPS_SCARE_CAPPED_DAMAGE;
    if (append_slot) {
        game->monster_count += U32_ONE;
    }

    if (scare_kind == FPS_SCARE_KIND_LIGHT_CUT) {
        uint32_t room_idx = game->hospital.active_room_index < FPS_HOSPITAL_ROOM_COUNT ?
            game->hospital.active_room_index : U32_ZERO;
        engine_result_ignore(fps_hospital_get_room_by_position(&game->hospital, game->player.position, &room_idx));
        game->hospital.active_room_index = room_idx;
        engine_result_ignore(fps_room_light_set(&game->room_lights, room_idx, false));
    } else if (scare_kind == FPS_SCARE_KIND_DOOR_SLAM) {
        uint32_t best_door = FPS_HOSPITAL_DOOR_COUNT;
        float best_dist = FPS_SCARE_DOOR_MAX_DIST;
        for (uint32_t d = U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; d += U32_ONE) {
            if (!game->hospital.doors[d].is_locked && game->hospital.doors[d].is_open) {
                float dist = vec3_distance(game->hospital.doors[d].position, game->player.position);
                if (dist < best_dist) { best_dist = dist; best_door = d; }
            }
        }
        if (best_door < FPS_HOSPITAL_DOOR_COUNT) {
            engine_result_ignore(fps_hospital_toggle_door(&game->hospital, best_door, NULL));
        }
    }

    float flinch_yaw = (director->scare_count % FPS_U32_TWO == U32_ZERO) ? -FPS_SCARE_FLINCH_YAW_DEG : FPS_SCARE_FLINCH_YAW_DEG;
    director->flinch_timer = FPS_SCARE_FLINCH_DURATION;
    director->flinch_pitch = FPS_SCARE_FLINCH_PITCH_DEG;
    director->flinch_yaw = flinch_yaw;
    director->vignette_alpha = FPS_SCARE_VIGNETTE_MAX;

    engine_result_ignore(fps_player_update_look(
        &game->player, flinch_yaw, FPS_SCARE_FLINCH_PITCH_DEG));

    FpsScareEvent event = {
        .scare_kind = scare_kind,
        .spawn_position = spawn_pos,
        .yaw_degrees = spawn_yaw,
        .audio_event = FPS_AUDIO_EVENT_MONSTER_ATTACK,
        .flinch_intensity = FPS_SCARE_FLINCH_PITCH_DEG,
        .vignette_intensity = FPS_SCARE_VIGNETTE_MAX,
        .is_triggered = true
    };
    director->last_event = event;
    director->state = FPS_SCARE_STATE_COOLDOWN;
    director->cooldown_timer = FPS_SCARE_DEFAULT_COOLDOWN;
    director->arm_timer = FPS_F32_ZERO;
    director->scare_count += U32_ONE;

    if (out_event != NULL) {
        *out_event = event;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_scare_director_step(
    FpsScareDirector *director,
    FpsGame *game,
    float delta_time,
    FpsFeedbackWriter *feedback)
{
    if (director == NULL || game == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    update_flinch(director, delta_time);

    if (director->state == FPS_SCARE_STATE_COOLDOWN) {
        director->cooldown_timer -= delta_time;
        if (director->cooldown_timer <= FPS_F32_ZERO) {
            director->state = FPS_SCARE_STATE_IDLE;
            director->cooldown_timer = FPS_F32_ZERO;
            director->arm_timer = FPS_F32_ZERO;
        }
        return ENGINE_RESULT_OK;
    }

    bool eligible = fps_scare_director_is_eligible(director, game);

    if (director->state == FPS_SCARE_STATE_IDLE) {
        if (eligible) {
            director->arm_timer += delta_time;
            if (director->arm_timer >= FPS_SCARE_ARM_DELAY) {
                director->state = FPS_SCARE_STATE_ARMED;
            }
        } else {
            director->arm_timer = FPS_F32_ZERO;
        }
        return ENGINE_RESULT_OK;
    }

    if (director->state == FPS_SCARE_STATE_ARMED) {
        if (!eligible) {
            return ENGINE_RESULT_OK;
        }
        uint32_t roll = next_rng(&director->rng_state) % FPS_SCARE_PERCENT_BASE;
        if (roll < FPS_SCARE_ROLL_THRESHOLD) {
            FpsScareEvent event = {0};
            uint32_t kind = director->scare_count % FPS_SCARE_KIND_COUNT;
            EngineResult status = fps_scare_director_trigger_manual(
                director, game, kind, &event);
            if (status == ENGINE_RESULT_OK && feedback != NULL) {
                engine_result_ignore(fps_feedback_emit_audio(
                    feedback, event.audio_event, event.spawn_position));
            }
        }
    }

    return ENGINE_RESULT_OK;
}
