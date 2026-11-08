#include "game/fps_monster.h"
#include <math.h>
#include <stddef.h>
#include "core/core_defs.h"
#include "game/fps_monster_defs.h"
#include "math/scalar_ops.h"

EngineResult fps_monster_init(
    FpsMonster *monster,
    uint32_t kind,
    Vec3 spawn_position,
    float patrol_radius)
{
    if (monster == NULL || kind >= FPS_MONSTER_KIND_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    monster->generation = FPS_U32_ONE;
    monster->persistent_id = FPS_U32_ZERO;
    monster->monster_kind = kind;
    monster->role = FPS_MONSTER_ROLE_MISSION;
    monster->position = spawn_position;
    monster->patrol_origin = spawn_position;
    monster->patrol_radius = patrol_radius;
    monster->yaw_degrees = FPS_F32_ZERO;
    monster->attack_timer = FPS_F32_ZERO;
    monster->state_timer = FPS_F32_ZERO;
    monster->last_hit_shot_id = U64_ZERO;
    monster->last_hit_attack_id = U32_ZERO;
    monster->attack_range = FPS_ATTACK_DIST_DEFAULT;
    monster->attack_cooldown = FPS_ATTACK_COOLDOWN_DEFAULT;
    monster->ai_state = (patrol_radius > FPS_F32_ZERO) ? FPS_AI_STATE_PATROL : FPS_AI_STATE_IDLE;
    monster->is_active = true;
    monster->blindness.is_blind = false;
    monster->blindness.remaining_seconds = FPS_F32_ZERO;
    monster->blindness.total_seconds = FPS_F32_ZERO;
    monster->blindness.generation = FPS_U32_ZERO;

    EngineResult status = fps_monster_anim_init(&monster->anim_ctrl);
    if (status == ENGINE_RESULT_OK) {
        status = fps_monster_nav_init(&monster->nav_path);
    }
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    FpsMonsterVisualProfile profile = {0};
    if (fps_monster_visuals_get_profile(kind, &profile) == ENGINE_RESULT_OK) {
        monster->attack_range = profile.body_radius + FPS_ATTACK_DIST_DEFAULT;
    }

    if (kind == FPS_MONSTER_CRAWLER) {
        monster->health = FPS_CRAWLER_HP;
        monster->max_health = FPS_CRAWLER_HP;
        monster->damage = FPS_CRAWLER_DMG;
        monster->move_speed = FPS_CRAWLER_SPEED;
        monster->detection_radius = FPS_CRAWLER_DETECT;
        monster->hearing_sensitivity = FPS_CRAWLER_HEARING;
    } else if (kind == FPS_MONSTER_TANK) {
        monster->health = FPS_TANK_HP;
        monster->max_health = FPS_TANK_HP;
        monster->damage = FPS_TANK_DMG;
        monster->move_speed = FPS_TANK_SPEED;
        monster->detection_radius = FPS_TANK_DETECT;
        monster->hearing_sensitivity = FPS_TANK_HEARING;
    } else if (kind == FPS_MONSTER_GOLEM) {
        monster->health = FPS_GOLEM_HP;
        monster->max_health = FPS_GOLEM_HP;
        monster->damage = FPS_GOLEM_DMG;
        monster->move_speed = FPS_GOLEM_SPEED;
        monster->detection_radius = FPS_GOLEM_DETECT;
        monster->hearing_sensitivity = FPS_GOLEM_HEARING;
    } else if (kind == FPS_MONSTER_MUTANT) {
        monster->health = FPS_MUTANT_HP;
        monster->max_health = FPS_MUTANT_HP;
        monster->damage = FPS_MUTANT_DMG;
        monster->move_speed = FPS_MUTANT_SPEED;
        monster->detection_radius = FPS_MUTANT_DETECT;
        monster->hearing_sensitivity = FPS_MUTANT_HEARING;
    } else if (kind == FPS_MONSTER_BRUTE) {
        monster->health = FPS_BRUTE_HP;
        monster->max_health = FPS_BRUTE_HP;
        monster->damage = FPS_BRUTE_DMG;
        monster->move_speed = FPS_BRUTE_SPEED;
        monster->detection_radius = FPS_BRUTE_DETECT;
        monster->hearing_sensitivity = FPS_BRUTE_HEARING;
    } else {
        monster->health = FPS_ZOMBIE_HP;
        monster->max_health = FPS_ZOMBIE_HP;
        monster->damage = FPS_ZOMBIE_DMG;
        monster->move_speed = FPS_ZOMBIE_SPEED;
        monster->detection_radius = FPS_ZOMBIE_DETECT;
        monster->hearing_sensitivity = FPS_ZOMBIE_HEARING;
    }
    engine_result_ignore(fps_ai_perception_init(&monster->perception, monster->generation));
    monster->perception.tuning.sight_range = monster->detection_radius;
    monster->perception.tuning.attack_range = monster->attack_range;
    return ENGINE_RESULT_OK;
}

EngineResult fps_monster_update_ai(
    FpsMonster *monster,
    Vec3 player_position,
    float player_noise_radius,
    float delta_time,
    uint32_t *out_audio_event,
    uint32_t *out_attack_damage)
{
    return fps_monster_update_ai_visible(monster, player_position, player_noise_radius,
        delta_time, true, out_audio_event, out_attack_damage);
}

EngineResult fps_monster_update_ai_visible(
    FpsMonster *monster, Vec3 player_position, float player_noise_radius, float delta_time,
    bool has_line_of_sight, uint32_t *out_audio_event, uint32_t *out_attack_damage)
{
    if (monster == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO || out_audio_event == NULL || out_attack_damage == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_audio_event = FPS_AUDIO_EVENT_NONE;
    *out_attack_damage = FPS_U32_ZERO;

    if (!monster->is_active || monster->ai_state == FPS_AI_STATE_DEAD) {
        return ENGINE_RESULT_OK;
    }
    if (monster->blindness.is_blind) {
        has_line_of_sight = false;
        player_noise_radius = FPS_F32_ZERO;
        if (monster->ai_state == FPS_AI_STATE_ATTACK) {
            monster->ai_state = FPS_AI_STATE_ALERT;
            monster->attack_timer = FPS_F32_ZERO;
        }
    }

    if (monster->attack_timer > FPS_F32_ZERO) {
        monster->attack_timer -= delta_time;
    }
    monster->state_timer += delta_time;
    if (monster->ai_state == FPS_AI_STATE_HURT && monster->state_timer >= monster->anim_ctrl.hit_duration) {
        monster->ai_state = FPS_AI_STATE_CHASE;
        monster->state_timer = FPS_F32_ZERO;
    }

    float dx = player_position.x - monster->position.x;
    float dz = player_position.z - monster->position.z;
    float dist = math_sqrt_f32(dx * dx + dz * dz);

    bool can_hear = (player_noise_radius * monster->hearing_sensitivity) >= dist;
    bool can_see = has_line_of_sight && dist <= monster->detection_radius;

    if (monster->ai_state == FPS_AI_STATE_IDLE || monster->ai_state == FPS_AI_STATE_PATROL) {
        if (can_see) {
            monster->ai_state = FPS_AI_STATE_CHASE;
            monster->state_timer = FPS_F32_ZERO;
            *out_audio_event = FPS_AUDIO_EVENT_MONSTER_GROWL;
        } else if (can_hear) {
            monster->ai_state = FPS_AI_STATE_ALERT;
            monster->state_timer = FPS_F32_ZERO;
            *out_audio_event = FPS_AUDIO_EVENT_MONSTER_GROWL;
        }
    } else if (monster->ai_state == FPS_AI_STATE_ALERT) {
        if (can_see) {
            monster->ai_state = FPS_AI_STATE_CHASE;
            monster->state_timer = FPS_F32_ZERO;
        } else if (monster->state_timer >= FPS_ALERT_DURATION) {
            monster->ai_state = (monster->patrol_radius > FPS_F32_ZERO) ? FPS_AI_STATE_PATROL : FPS_AI_STATE_IDLE;
            monster->state_timer = FPS_F32_ZERO;
        }
    }

    if (monster->ai_state == FPS_AI_STATE_CHASE) {
        if (dist > FPS_F32_ZERO) {
            float angle_rad = atan2f(dx, dz);
            monster->yaw_degrees = math_rad_to_deg_f32(angle_rad);

            if (dist > monster->attack_range) {
                float step = monster->move_speed * delta_time;
                monster->position.x += (dx / dist) * step;
                monster->position.z += (dz / dist) * step;
            } else {
                monster->ai_state = FPS_AI_STATE_ATTACK;
            }
        }
        if (monster->state_timer >= FPS_GROWL_INTERVAL) {
            monster->state_timer = FPS_F32_ZERO;
            *out_audio_event = FPS_AUDIO_EVENT_MONSTER_GROWL;
        }
    } else if (monster->ai_state == FPS_AI_STATE_ATTACK) {
        if (dist > FPS_F32_ZERO) {
            float angle_rad = atan2f(dx, dz);
            monster->yaw_degrees = math_rad_to_deg_f32(angle_rad);
        }
        float attack_reach = monster->attack_range * FPS_ATTACK_LEEWAY;
        bool in_range = has_line_of_sight && dist <= attack_reach;
        if (in_range && dist > monster->attack_range * FPS_F32_HALF &&
            (monster->anim_ctrl.anim_state != FPS_MONSTER_ANIM_STATE_ATTACK ||
             monster->anim_ctrl.anim_time < monster->anim_ctrl.attack_marker_time)) {
            float lunge_step = (monster->move_speed * FPS_ATTACK_LUNGE_SPEED_FACTOR) * delta_time;
            monster->position.x += (dx / dist) * lunge_step;
            monster->position.z += (dz / dist) * lunge_step;
        }
        bool deal_dmg = false;
        bool score_dead = false;
        EngineResult anim_status = fps_monster_anim_update(
            &monster->anim_ctrl, monster->ai_state, delta_time, in_range, &deal_dmg, &score_dead);
        if (anim_status != ENGINE_RESULT_OK) {
            return anim_status;
        }
        if (deal_dmg) {
            monster->attack_timer = monster->attack_cooldown;
            *out_attack_damage = monster->damage;
            *out_audio_event = FPS_AUDIO_EVENT_MONSTER_ATTACK;
        }
        if (!in_range) {
            monster->ai_state = FPS_AI_STATE_CHASE;
        }
    } else if (monster->ai_state == FPS_AI_STATE_PATROL && monster->patrol_radius > FPS_F32_ZERO) {
        float px = monster->position.x - monster->patrol_origin.x;
        float pz = monster->position.z - monster->patrol_origin.z;
        float pdist = math_sqrt_f32(px * px + pz * pz);
        if (pdist >= monster->patrol_radius) {
            monster->yaw_degrees += FPS_MONSTER_PATROL_TURN_DEG;
        }
        float rad = math_deg_to_rad_f32(monster->yaw_degrees);
        monster->position.x += sinf(rad) * (monster->move_speed * FPS_F32_HALF) * delta_time;
        monster->position.z += cosf(rad) * (monster->move_speed * FPS_F32_HALF) * delta_time;
    }

    return ENGINE_RESULT_OK;
}

EngineResult fps_monster_apply_damage(
    FpsMonster *monster,
    uint32_t damage,
    uint32_t *out_audio_event)
{
    if (monster == NULL || out_audio_event == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_audio_event = FPS_AUDIO_EVENT_MONSTER_HIT;
    if (!monster->is_active || damage == FPS_U32_ZERO) { *out_audio_event = FPS_AUDIO_EVENT_NONE; return ENGINE_RESULT_OK; }
    if (monster->health > damage) {
        monster->health -= damage;
        monster->ai_state = FPS_AI_STATE_HURT;
        monster->state_timer = FPS_F32_ZERO;
        monster->anim_ctrl.anim_time = FPS_F32_ZERO;
        bool unused_damage = false;
        bool unused_score = false;
        engine_result_ignore(fps_monster_anim_update(&monster->anim_ctrl, FPS_AI_STATE_HURT, FPS_F32_ZERO, false, &unused_damage, &unused_score));
    } else {
        monster->health = FPS_U32_ZERO;
        monster->ai_state = FPS_AI_STATE_DEAD;
        monster->is_active = false;
        bool deal_dmg = false;
        bool score_dead = false;
        engine_result_ignore(fps_monster_anim_update(
            &monster->anim_ctrl, FPS_AI_STATE_DEAD, FPS_F32_ZERO, false, &deal_dmg, &score_dead));
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_monster_apply_blindness(FpsMonster *monster, float duration_seconds)
{
    if (monster == NULL || !isfinite(duration_seconds) || duration_seconds < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!monster->is_active || monster->ai_state == FPS_AI_STATE_DEAD) {
        return ENGINE_RESULT_OK;
    }
    monster->blindness.is_blind = (duration_seconds > FPS_F32_ZERO);
    monster->blindness.remaining_seconds = duration_seconds;
    monster->blindness.total_seconds = duration_seconds;
    monster->blindness.generation += FPS_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult fps_monster_get_mesh_path(
    const FpsMonster *monster,
    const char **out_mesh_path)
{
    if (monster == NULL || out_mesh_path == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsMonsterVisualProfile profile = {0};
    EngineResult status = fps_monster_visuals_get_profile(monster->monster_kind, &profile);
    if (status == ENGINE_RESULT_OK) {
        *out_mesh_path = profile.mesh_key;
        return ENGINE_RESULT_OK;
    }
    *out_mesh_path = FPS_PATH_ZOMBIE;
    return ENGINE_RESULT_OK;
}