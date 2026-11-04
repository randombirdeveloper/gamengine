#include "game/fps_melee.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_combat.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_interaction_focus_defs.h"
#include "game/fps_monster_defs.h"
#include "game/fps_monster_visuals.h"
#include "math/math_defs.h"
#include "math/scalar_ops.h"

static float dist_point_to_segment(Vec3 point, Vec3 seg_a, Vec3 seg_b, Vec3 *out_closest)
{
    Vec3 ab = vec3_sub(seg_b, seg_a);
    Vec3 ap = vec3_sub(point, seg_a);
    float ab_len_sq = vec3_dot(ab, ab);
    if (ab_len_sq <= MATH_EPSILON_F32) {
        if (out_closest != NULL) { *out_closest = seg_a; }
        return vec3_distance(point, seg_a);
    }
    float t = math_clamp_f32(vec3_dot(ap, ab) / ab_len_sq, MATH_ZERO_F32, MATH_ONE_F32);
    Vec3 proj = vec3_add(seg_a, vec3_scale(ab, t));
    if (out_closest != NULL) { *out_closest = proj; }
    return vec3_distance(point, proj);
}

static bool target_already_hit(const FpsMeleeState *melee, uint32_t monster_index)
{
    for (uint32_t i = U32_ZERO; i < melee->hit_count; i += U32_ONE) {
        if (melee->hit_targets[i] == monster_index) {
            return true;
        }
    }
    return false;
}

EngineResult fps_melee_init(FpsMeleeState *melee)
{
    if (melee == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsMeleeState zero = {0};
    *melee = zero;
    melee->attack_id = FPS_MELEE_ATTACK_ID_INIT;
    melee->phase = FPS_MELEE_PHASE_IDLE;
    melee->windup_duration = FPS_MELEE_WINDUP_DEFAULT;
    melee->active_duration = FPS_MELEE_ACTIVE_DEFAULT;
    melee->recovery_duration = FPS_MELEE_RECOVERY_DEFAULT;
    return ENGINE_RESULT_OK;
}

EngineResult fps_melee_start_attack(FpsMeleeState *melee, uint32_t *out_audio_event)
{
    if (melee == NULL || out_audio_event == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    melee->attack_id += U32_ONE;
    melee->phase = FPS_MELEE_PHASE_WINDUP;
    melee->timer = MATH_ZERO_F32;
    melee->hit_count = U32_ZERO;
    melee->has_prev_pose = false;
    *out_audio_event = FPS_AUDIO_EVENT_KNIFE_SLASH;
    return ENGINE_RESULT_OK;
}

EngineResult fps_melee_cancel(FpsMeleeState *melee)
{
    if (melee == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    melee->phase = FPS_MELEE_PHASE_IDLE;
    melee->timer = MATH_ZERO_F32;
    melee->hit_count = U32_ZERO;
    melee->has_prev_pose = false;
    return ENGINE_RESULT_OK;
}

static void check_monster_contact(
    FpsMeleeState *melee,
    const FpsHospital *hospital,
    Vec3 curr_root,
    Vec3 curr_tip,
    const FpsPlayer *player,
    const FpsMonster *monster,
    uint32_t m_idx,
    uint32_t backstab_dmg,
    uint32_t slash_dmg,
    uint32_t *out_audio_event,
    FpsMeleeHit *out_hits,
    size_t *out_hit_count)
{
    FpsMonsterVisualProfile prof = {0};
    if (fps_monster_visuals_get_profile(monster->monster_kind, &prof) != ENGINE_RESULT_OK) { return; }
    float body_height = (monster->role == FPS_MONSTER_ROLE_TRAINING) ? FPS_INTERACT_TARGET_HEIGHT : prof.body_height;
    float body_radius = (monster->role == FPS_MONSTER_ROLE_TRAINING) ? FPS_INTERACT_TARGET_HALF_W : prof.body_radius;
    Vec3 monster_center = monster->position;
    monster_center.y += body_height * FPS_F32_HALF;

    Vec3 closest_blade = vec3_zero();
    float dist_blade = dist_point_to_segment(monster_center, curr_root, curr_tip, &closest_blade);
    Vec3 closest_sweep = vec3_zero();
    float dist_sweep = dist_point_to_segment(monster_center, melee->prev_tip, curr_tip, &closest_sweep);
    float best_dist = dist_blade < dist_sweep ? dist_blade : dist_sweep;
    Vec3 contact_pt = dist_blade < dist_sweep ? closest_blade : closest_sweep;

    float reach = body_radius + FPS_MELEE_REACH_RADIUS;
    if (best_dist > reach) {
        return;
    }

    Vec3 to_target = vec3_sub(monster_center, curr_root);
    float ray_len = vec3_length(to_target);
    if (ray_len > MATH_EPSILON_F32 && hospital != NULL) {
        float obstruction = ray_len;
        bool blocked = false;
        EngineResult ray_res = fps_hospital_raycast(
            hospital, ray3_create(curr_root, to_target), ray_len, &obstruction, &blocked);
        if (ray_res == ENGINE_RESULT_OK && blocked && obstruction < (ray_len - FPS_MELEE_CLEARANCE_EPSILON)) {
            return;
        }
    }

    bool is_bs = fps_combat_monster_back_exposed(monster, player->position);
    uint32_t dmg = is_bs ? backstab_dmg : slash_dmg;

    if (melee->hit_count < FPS_MELEE_MAX_TARGETS) {
        melee->hit_targets[melee->hit_count] = m_idx;
        melee->hit_count += U32_ONE;
    }

    if (out_hits != NULL && out_hit_count != NULL) {
        FpsMeleeHit hit = {0};
        hit.monster_index = m_idx;
        hit.damage = dmg;
        hit.is_backstab = is_bs;
        hit.hit_position = contact_pt;
        Vec3 normal = vec3_sub(contact_pt, monster_center);
        hit.hit_normal = vec3_length(normal) > MATH_EPSILON_F32 ? vec3_normalize(normal) : vec3_create(MATH_ZERO_F32, MATH_ONE_F32, MATH_ZERO_F32);
        out_hits[*out_hit_count] = hit;
        *out_hit_count += SIZE_ONE;
    }
    *out_audio_event = FPS_AUDIO_EVENT_KNIFE_HIT;
}

EngineResult fps_melee_step(
    FpsMeleeState *melee,
    float delta_time,
    const FpsHospital *hospital,
    Vec3 curr_root,
    Vec3 curr_tip,
    const FpsPlayer *player,
    const FpsMonster *monsters,
    size_t monster_count,
    uint32_t backstab_dmg,
    uint32_t slash_dmg,
    uint32_t *out_audio_event,
    FpsMeleeHit *out_hits,
    size_t *out_hit_count)
{
    if (melee == NULL || player == NULL || out_audio_event == NULL ||
        !isfinite(delta_time) || delta_time < MATH_ZERO_F32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (out_hit_count != NULL) {
        *out_hit_count = SIZE_ZERO;
    }
    *out_audio_event = FPS_AUDIO_EVENT_NONE;
    if (melee->phase == FPS_MELEE_PHASE_IDLE) {
        return ENGINE_RESULT_OK;
    }

    melee->timer += delta_time;
    float t_windup = melee->windup_duration;
    float t_active = t_windup + melee->active_duration;
    float t_total = t_active + melee->recovery_duration;

    if (melee->timer < t_windup) {
        melee->phase = FPS_MELEE_PHASE_WINDUP;
    } else if (melee->timer < t_active) {
        melee->phase = FPS_MELEE_PHASE_ACTIVE;
    } else if (melee->timer < t_total) {
        melee->phase = FPS_MELEE_PHASE_RECOVERY;
    } else {
        melee->phase = FPS_MELEE_PHASE_IDLE;
        melee->has_prev_pose = false;
        return ENGINE_RESULT_OK;
    }

    if (melee->phase == FPS_MELEE_PHASE_ACTIVE && melee->has_prev_pose && monsters != NULL) {
        for (size_t i = SIZE_ZERO; i < monster_count; i += SIZE_ONE) {
            const FpsMonster *m = &monsters[i];
            if (!m->is_active || m->ai_state == FPS_AI_STATE_DEAD) {
                continue;
            }
            if (target_already_hit(melee, (uint32_t)i)) {
                continue;
            }
            check_monster_contact(melee, hospital, curr_root, curr_tip, player, m,
                (uint32_t)i, backstab_dmg, slash_dmg, out_audio_event, out_hits, out_hit_count);
        }
    }

    melee->prev_root = curr_root;
    melee->prev_tip = curr_tip;
    melee->has_prev_pose = true;
    return ENGINE_RESULT_OK;
}
