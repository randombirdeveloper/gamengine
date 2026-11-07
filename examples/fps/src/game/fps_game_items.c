#include "game/fps_game_items.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"
#include "game/fps_combat.h"
#include "game/fps_game.h"
#include "game/fps_game_items_defs.h"
#include "game/fps_hospital_props.h"
#include "game/fps_monster.h"
#include "game/fps_monster_defs.h"
#include "game/fps_player_defs.h"
#include "game/fps_surface_query.h"
#include "math/ray3.h"
#include "math/scalar_ops.h"

static bool line_visible(const FpsGame *game, Vec3 origin, Vec3 target)
{
    Vec3 delta = vec3_sub(target, origin);
    float distance = vec3_length(delta);
    if (distance <= FPS_F32_ZERO) { return true; }
    Ray3 ray = ray3_create(origin, delta);
    float wall_dist = distance;
    uint32_t wall_idx = FPS_U32_ZERO;
    if (fps_build_wall_raycast(&game->build_walls, ray, distance, &wall_dist, &wall_idx) == ENGINE_RESULT_OK &&
        wall_dist < distance - FPS_THROWABLE_COLLISION_EPSILON) {
        return false;
    }
    FpsSurfaceHit hit = {0};
    EngineResult status = fps_surface_query_ray(&game->hospital, ray, distance, &hit);
    return status == ENGINE_RESULT_OK && (!hit.hit || hit.distance >= distance - FPS_THROWABLE_COLLISION_EPSILON);
}

static EngineResult apply_grenade(
    FpsGame *game, const FpsThrowableExplosion *explosion, FpsFeedbackWriter *feedback)
{
    bool frenzy = false;
    engine_result_ignore(fps_noise_field_add_shot(&game->noise_field, FPS_WEAPON_AK47, explosion->position, &frenzy));
    if (feedback != NULL) {
        engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_EXPLOSION, explosion->position));
        FpsFeedbackEvent impact = {
            .kind = FPS_FEEDBACK_IMPACT,
            .shot_id = FPS_THROWABLE_PARTICLE_SHOT_ID,
            .position = explosion->position,
            .normal = vec3_create(FPS_F32_ZERO, FPS_GRENADE_PARTICLE_NORMAL_Y, FPS_F32_ZERO)
        };
        engine_result_ignore(fps_feedback_emit(feedback, &impact));
    }
    uint32_t destroyed_walls = FPS_U32_ZERO;
    engine_result_ignore(fps_hospital_damage_props_in_radius(
        &game->hospital, explosion->position, explosion->radius, explosion->damage, NULL));
    engine_result_ignore(fps_build_wall_damage_in_radius(
        &game->build_walls, explosion->position, explosion->radius, explosion->damage, &destroyed_walls));
    if (destroyed_walls > FPS_U32_ZERO) { game->hospital.nav_revision += FPS_U32_ONE; }
    for (uint32_t index = FPS_U32_ZERO; index < game->monster_count; index += FPS_U32_ONE) {
        FpsMonster *monster = &game->monsters[index];
        float distance = vec3_distance(explosion->position, monster->position);
        if (!monster->is_active || distance > explosion->radius ||
            !line_visible(game, explosion->position, monster->position)) { continue; }
        float ratio = math_clamp_f32(FPS_F32_ONE - distance / explosion->radius, FPS_F32_ZERO, FPS_F32_ONE);
        uint32_t damage = (uint32_t)((float)explosion->damage * ratio);
        if (damage == FPS_U32_ZERO) { damage = FPS_U32_ONE; }
        FpsDamageRequest request = {
            .source_id = explosion->source_id,
            .weapon = game->weapons.active_slot,
            .monster_index = index,
            .target_generation = monster->generation,
            .session_generation = game->session_generation,
            .damage = damage,
            .hit_position = monster->position,
            .hit_normal = vec3_create(FPS_F32_ZERO, FPS_GAME_ITEMS_HIT_NORMAL_Y, FPS_F32_ZERO)
        };
        EngineResult status = fps_combat_apply_damage(game, &request, feedback);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    float player_distance = vec3_distance(explosion->position, game->player.position);
    if (player_distance <= explosion->radius && line_visible(game, explosion->position, game->player.position)) {
        float ratio = math_clamp_f32(FPS_F32_ONE - player_distance / explosion->radius, FPS_F32_ZERO, FPS_F32_ONE);
        uint32_t raw = (uint32_t)((float)explosion->damage * ratio);
        uint32_t defense = FPS_U32_ZERO;
        uint32_t taken = FPS_U32_ZERO;
        EngineResult status = fps_equipment_get_total_defense(&game->equipment, &defense);
        if (status == ENGINE_RESULT_OK && raw > FPS_U32_ZERO) {
            status = fps_player_apply_damage(&game->player, raw, defense, &taken);
        }
        if (status != ENGINE_RESULT_OK) { return status; }
        if (taken > FPS_U32_ZERO) {
            engine_result_ignore(fps_progression_record_damage_taken(&game->progression, (float)taken));
        }
        if (game->player.health == FPS_U32_ZERO) { game->is_game_over = true; }
    }
    float shake_rad = game->interaction_tuning.throwable.feedback.grenade_shake_radius;
    if (player_distance <= shake_rad && shake_rad > FPS_F32_ZERO) {
        float shake_ratio = FPS_F32_ONE - player_distance / shake_rad;
        float shake_amp = game->interaction_tuning.throwable.feedback.grenade_shake_amplitude_degrees * shake_ratio;
        game->player.pitch_degrees = math_clamp_f32(game->player.pitch_degrees - shake_amp,
            FPS_PLAYER_PITCH_MIN, FPS_PLAYER_PITCH_MAX);
    }
    return ENGINE_RESULT_OK;
}

static void apply_flash(FpsGame *game, const FpsThrowableExplosion *explosion, FpsFeedbackWriter *feedback)
{
    bool frenzy = false;
    engine_result_ignore(fps_noise_field_add_shot(&game->noise_field, FPS_WEAPON_GLOCK, explosion->position, &frenzy));
    if (feedback != NULL) {
        engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_FLASHBANG, explosion->position));
    }
    for (uint32_t index = FPS_U32_ZERO; index < game->monster_count; index += FPS_U32_ONE) {
        FpsMonster *monster = &game->monsters[index];
        if (!monster->is_active) { continue; }
        float distance = vec3_distance(explosion->position, monster->position);
        if (distance <= explosion->radius && line_visible(game, explosion->position, monster->position)) {
            engine_result_ignore(fps_monster_apply_blindness(monster,
                game->interaction_tuning.throwable.flash.monster_blind_seconds));
        }
    }
    Vec3 eye = game->player.position;
    eye.y += game->player.current_eye_height;
    float distance = vec3_distance(explosion->position, eye);
    if (distance > explosion->radius || !line_visible(game, explosion->position, eye)) { return; }
    float dist_ratio = math_clamp_f32(FPS_F32_ONE - distance / explosion->radius, FPS_F32_ZERO, FPS_F32_ONE);
    Vec3 to_exp = vec3_normalize(vec3_sub(explosion->position, eye));
    float yr = math_deg_to_rad_f32(game->player.yaw_degrees);
    float pr = math_deg_to_rad_f32(game->player.pitch_degrees);
    Vec3 fwd = vec3_normalize(vec3_create(sinf(yr) * cosf(pr), -sinf(pr), cosf(yr) * cosf(pr)));
    float dot = vec3_dot(fwd, to_exp);
    float facing = (dot > FPS_F32_ZERO) ? (FPS_F32_HALF + FPS_F32_HALF * dot) : FPS_FLASH_MIN_FACING;
    float strength = dist_ratio * facing;
    if (strength > game->throwables.flash_alpha) { game->throwables.flash_alpha = strength; }
}

static void check_kinetic_monster_contacts(FpsGame *game, float delta_time)
{
    for (uint32_t i = FPS_U32_ZERO; i < FPS_THROWABLE_CAPACITY; i += FPS_U32_ONE) {
        FpsThrowable *item = &game->throwables.items[i];
        if (!item->is_active || (item->kind != FPS_THROWABLE_KIND_ROCK && item->kind != FPS_THROWABLE_KIND_WEAPON)) {
            continue;
        }
        Vec3 next_pos = vec3_add(item->position, vec3_scale(item->velocity, delta_time));
        for (uint32_t m = FPS_U32_ZERO; m < game->monster_count; m += FPS_U32_ONE) {
            const FpsMonster *mon = &game->monsters[m];
            if (!mon->is_active || mon->ai_state == FPS_AI_STATE_DEAD) { continue; }
            float dx0 = item->position.x - mon->position.x;
            float dz0 = item->position.z - mon->position.z;
            float dx1 = next_pos.x - mon->position.x;
            float dz1 = next_pos.z - mon->position.z;
            float dist0 = sqrtf(dx0 * dx0 + dz0 * dz0);
            float dist1 = sqrtf(dx1 * dx1 + dz1 * dz1);
            if (dist0 <= FPS_THROWABLE_MONSTER_HIT_RADIUS || dist1 <= FPS_THROWABLE_MONSTER_HIT_RADIUS) {
                item->position = mon->position;
                item->velocity = vec3_zero();
                item->fuse_remaining = FPS_F32_ZERO;
                break;
            }
        }
    }
}

static EngineResult apply_kinetic_throwable(
    FpsGame *game, const FpsThrowableExplosion *explosion, FpsFeedbackWriter *feedback)
{
    if (feedback != NULL) {
        engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_KNIFE_HIT, explosion->position));
        FpsFeedbackEvent impact = {
            .kind = FPS_FEEDBACK_IMPACT,
            .shot_id = FPS_THROWABLE_PARTICLE_SHOT_ID,
            .position = explosion->position,
            .normal = vec3_create(FPS_F32_ZERO, FPS_GAME_ITEMS_HIT_NORMAL_Y, FPS_F32_ZERO)
        };
        engine_result_ignore(fps_feedback_emit(feedback, &impact));
    }
    if (explosion->damage > FPS_U32_ZERO) {
        engine_result_ignore(fps_hospital_damage_props_in_radius(
            &game->hospital, explosion->position, FPS_THROWABLE_MONSTER_HIT_RADIUS, explosion->damage, NULL));
    }
    uint32_t hit_monster = game->monster_count;
    float best_dist = FPS_THROWABLE_MONSTER_HIT_RADIUS;
    for (uint32_t index = FPS_U32_ZERO; index < game->monster_count; index += FPS_U32_ONE) {
        FpsMonster *monster = &game->monsters[index];
        if (!monster->is_active || monster->ai_state == FPS_AI_STATE_DEAD) { continue; }
        float dx = explosion->position.x - monster->position.x;
        float dz = explosion->position.z - monster->position.z;
        float horiz_dist = sqrtf(dx * dx + dz * dz);
        if (horiz_dist <= best_dist) {
            best_dist = horiz_dist;
            hit_monster = index;
        }
        if (horiz_dist <= explosion->radius && monster->role != FPS_MONSTER_ROLE_TRAINING &&
            (monster->ai_state == FPS_AI_STATE_IDLE || monster->ai_state == FPS_AI_STATE_PATROL)) {
            monster->ai_state = FPS_AI_STATE_CHASE;
        }
    }
    if (hit_monster < game->monster_count && explosion->damage > FPS_U32_ZERO) {
        FpsMonster *target = &game->monsters[hit_monster];
        float kinetic_bonus = FPS_F32_ZERO;
        if (game->physical_carrying.count > FPS_U32_ZERO) {
            engine_result_ignore(fps_physical_carrying_check_impact(
                &game->physical_carrying, game->physical_carrying.objects[FPS_U32_ZERO].id,
                target->position, FPS_THROWABLE_MONSTER_HIT_RADIUS, &kinetic_bonus));
        }
        FpsDamageRequest request = {
            .source_id = explosion->source_id,
            .weapon = explosion->kind == FPS_THROWABLE_KIND_WEAPON ? explosion->weapon_type : game->weapons.active_slot,
            .monster_index = hit_monster,
            .target_generation = target->generation,
            .session_generation = game->session_generation,
            .damage = explosion->damage + (uint32_t)kinetic_bonus,
            .hit_position = target->position,
            .hit_normal = vec3_create(FPS_F32_ZERO, FPS_GAME_ITEMS_HIT_NORMAL_Y, FPS_F32_ZERO)
        };
        EngineResult status = fps_combat_apply_damage(game, &request, feedback);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    Vec3 drop_pos = vec3_create(
        explosion->position.x, game->weapon_pickups.tuning.floor_y, explosion->position.z);
    if (explosion->kind == FPS_THROWABLE_KIND_WEAPON) {
        engine_result_ignore(fps_weapon_pickups_spawn_dropped(
            &game->weapon_pickups, drop_pos, explosion->weapon_type,
            explosion->current_mag, explosion->reserve_ammo, NULL));
    } else if (explosion->kind == FPS_THROWABLE_KIND_ROCK) {
        if (fps_build_wall_spawn(&game->build_walls, explosion->position, game->player.yaw_degrees, NULL) == ENGINE_RESULT_OK) {
            game->hospital.nav_revision += FPS_U32_ONE;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_game_items_step_actions(
    FpsGame *game, const FpsGameInput *input, float delta_time, FpsFeedbackWriter *feedback)
{
    if (game == NULL || input == NULL || !isfinite(delta_time) || delta_time < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!game->has_interaction_tuning) { return ENGINE_RESULT_OK; }
    engine_result_ignore(fps_physical_carrying_update(
        &game->physical_carrying, FPS_U32_ONE, game->player.position, quat_identity(), delta_time));
    engine_result_ignore(fps_physical_carrying_step_physics(
        &game->physical_carrying, delta_time, game->throwables.tuning.gravity));
    bool trick_playing = (game->weapons.vm_anim.is_playing && game->weapons.vm_anim.state == FPS_VM_ANIM_STATE_TRICK);
    bool hand_busy = game->interaction.active_hand_action != FPS_HAND_ACTION_NONE ||
        game->weapons.slots[game->weapons.active_slot].is_reloading || trick_playing;
    bool thrown = false;
    EngineResult status = ENGINE_RESULT_OK;
    if (!hand_busy && input->throw_grenade) {
        status = fps_throwables_throw(&game->throwables, &game->player, FPS_THROWABLE_KIND_GRENADE, &thrown);
    } else if (!hand_busy && input->throw_flash) {
        status = fps_throwables_throw(&game->throwables, &game->player, FPS_THROWABLE_KIND_FLASH, &thrown);
    } else if (!hand_busy && input->throw_smoke) {
        status = fps_throwables_throw(&game->throwables, &game->player, FPS_THROWABLE_KIND_SMOKE, &thrown);
    } else if (!hand_busy && input->throw_rock) {
        status = fps_throwables_throw(&game->throwables, &game->player, FPS_THROWABLE_KIND_ROCK, &thrown);
        if (thrown) {
            float dmg_pot = FPS_F32_ZERO;
            engine_result_ignore(fps_physical_carrying_throw(&game->physical_carrying, FPS_U32_ONE,
                vec3_create(FPS_F32_ZERO, FPS_THROWABLE_ROCK_UPWARD_SPEED, FPS_THROWABLE_ROCK_THROW_SPEED), &dmg_pot));
        }
    } else if (!hand_busy && input->throw_weapon) {
        status = fps_throwables_throw_weapon(&game->throwables, &game->player, &game->weapons, &thrown);
    } else if (!hand_busy && input->weapon_trick && game->weapons.active_slot != FPS_WEAPON_KNIFE) {
        status = fps_viewmodel_anim_play_trick(&game->weapons.vm_anim,
            game->weapons.active_slot, &game->interaction_tuning.weapon_trick);
        engine_result_ignore(fps_weapon_inspect_start(
            &game->weapons.inspect, game->weapons.active_slot, vec3_zero(), quat_identity()));
    }
    if (thrown) {
        engine_result_ignore(fps_progression_record_resource_used(&game->progression, false));
    }
    FpsThrowableExplosionBatch explosions = {0};
    if (status == ENGINE_RESULT_OK) {
        check_kinetic_monster_contacts(game, delta_time);
        status = fps_throwables_step_walls(&game->throwables, &game->hospital, &game->build_walls, delta_time, &explosions);
    }
    for (uint32_t index = FPS_U32_ZERO; status == ENGINE_RESULT_OK && index < explosions.count; index += FPS_U32_ONE) {
        const FpsThrowableExplosion *explosion = &explosions.entries[index];
        if (explosion->kind == FPS_THROWABLE_KIND_GRENADE) {
            status = apply_grenade(game, explosion, feedback);
        } else if (explosion->kind == FPS_THROWABLE_KIND_FLASH) {
            apply_flash(game, explosion, feedback);
        } else if (explosion->kind == FPS_THROWABLE_KIND_SMOKE) {
            status = fps_throwables_spawn_smoke(&game->throwables, explosion->position, explosion->radius, FPS_THROWABLE_SMOKE_DURATION);
            if (feedback != NULL) {
                engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_SMOKE_DEPLOY, explosion->position));
            }
        } else {
            status = apply_kinetic_throwable(game, explosion, feedback);
        }
        if (status == ENGINE_RESULT_OK) {
            status = fps_throwables_acknowledge(&game->throwables, explosion);
        }
    }
    return status;
}
