#include "game/fps_shot.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_combat.h"
#include "game/fps_game_defs.h"
#include "game/fps_monster_defs.h"
#include "game/fps_recoil.h"
#include "game/fps_shot_defs.h"
#include "game/fps_weapon_defs.h"
#include "game/fps_weapon_pose.h"
#include "math/scalar_ops.h"

static void accumulate_damage(FpsShotResult *out_result, int32_t monster_index, uint32_t damage, bool is_backstab)
{
    for (size_t index = INDEX_FIRST; index < out_result->damage_count; index += INDEX_STEP) {
        if (out_result->monster_damages[index].monster_index == monster_index) {
            out_result->monster_damages[index].total_damage += damage;
            out_result->monster_damages[index].hit_count += U32_ONE;
            if (is_backstab) { out_result->monster_damages[index].is_backstab = true; }
            return;
        }
    }
    if (out_result->damage_count < out_result->damage_capacity) {
        size_t index = out_result->damage_count;
        out_result->monster_damages[index] = (FpsDamageAccum){
            .monster_index = monster_index, .total_damage = damage,
            .hit_count = U32_ONE, .is_backstab = is_backstab};
        out_result->damage_count += SIZE_ONE;
    }
}

static EngineResult resolve_aim_point(
    const FpsShotRequest *request, Ray3 camera_ray, float range, Vec3 *out_point, float *out_dist,
    int32_t *out_monster, Ray3AabbContact *out_contact, bool *out_backstab)
{
    FpsSurfaceHit world_hit = {0};
    EngineResult status = fps_surface_query_ray(request->hospital, camera_ray, range, &world_hit);
    if (status != ENGINE_RESULT_OK) { return status; }
    float best_dist = world_hit.hit ? world_hit.distance : range;
    int32_t best_monster = FPS_TARGET_INDEX_NONE;
    Ray3AabbContact best_contact = {0};
    bool backstab = false;
    for (uint32_t index = FPS_U32_ZERO; index < request->monster_count; index += FPS_U32_ONE) {
        const FpsMonster *monster = &request->monsters[index];
        if (!monster->is_active) { continue; }
        Ray3AabbContact contact = {0};
        if (ray3_intersect_aabb_contact(camera_ray, fps_combat_monster_bounds(monster), true, &contact)) {
            float dist = (float)fmax(contact.entry, DOUBLE_ZERO);
            if (dist < best_dist) {
                best_dist = dist;
                best_monster = (int32_t)index;
                best_contact = contact;
                backstab = fps_combat_monster_back_exposed(monster, request->player->position);
            }
        }
    }
    *out_point = ray3_at(camera_ray, best_dist);
    *out_dist = best_dist;
    *out_monster = best_monster;
    *out_contact = best_contact;
    *out_backstab = backstab;
    return ENGINE_RESULT_OK;
}

static Vec3 compute_pellet_direction(
    Vec3 muzzle_dir, Vec3 right, Vec3 up, uint64_t shot_id, uint32_t weapon,
    uint32_t index, uint32_t count, float eff_spread_rad)
{
    Vec2 offset = fps_recoil_compute_pellet_spread_offset(shot_id, weapon, index, count, eff_spread_rad);
    if (fabsf(offset.x) <= MATH_EPSILON_F32 && fabsf(offset.y) <= MATH_EPSILON_F32) {
        return muzzle_dir;
    }
    Vec3 delta = vec3_add(vec3_scale(right, offset.x), vec3_scale(up, offset.y));
    return vec3_normalize(vec3_add(muzzle_dir, delta));
}

static void trace_single_pellet(
    const FpsShotRequest *request, const FpsWeaponProfile *profile, Ray3 ray, uint32_t pellet_idx,
    FpsShotResult *out_result)
{
    FpsSurfaceHit world_hit = {0};
    engine_result_ignore(fps_surface_query_ray(request->hospital, ray, profile->range, &world_hit));
    float best_dist = world_hit.hit ? world_hit.distance : profile->range;
    int32_t hit_monster = FPS_TARGET_INDEX_NONE;
    Ray3AabbContact best_contact = {0};
    bool backstab = false;
    for (uint32_t index = FPS_U32_ZERO; index < request->monster_count; index += FPS_U32_ONE) {
        const FpsMonster *monster = &request->monsters[index];
        if (!monster->is_active) { continue; }
        Ray3AabbContact contact = {0};
        if (ray3_intersect_aabb_contact(ray, fps_combat_monster_bounds(monster), true, &contact)) {
            float dist = (float)fmax(contact.entry, DOUBLE_ZERO);
            if (dist < best_dist) {
                best_dist = dist;
                hit_monster = (int32_t)index;
                best_contact = contact;
                backstab = fps_combat_monster_back_exposed(monster, request->player->position);
            }
        }
    }
    FpsPelletHit *pellet = &out_result->pellet_hits[out_result->pellet_count];
    *pellet = (FpsPelletHit){.pellet_index = pellet_idx, .ray = ray};
    if (hit_monster >= FPS_I32_ZERO) {
        const FpsMonster *m = &request->monsters[(uint32_t)hit_monster];
        bool knife = request->weapons->active_slot == FPS_WEAPON_KNIFE;
        uint32_t dmg = knife && backstab ? profile->backstab_damage : profile->damage;
        pellet->is_monster = true;
        pellet->monster_index = hit_monster;
        pellet->is_backstab = backstab;
        pellet->damage = dmg;
        pellet->surface_hit = (FpsSurfaceHit){
            .hit = true, .distance = best_dist, .position = ray3_at(ray, best_dist),
            .normal = best_contact.normal, .surface = {
                .kind = FPS_SURFACE_NPC, .material = FPS_MATERIAL_FLESH,
                .receiver = {FPS_SURFACE_NPC, (uint32_t)hit_monster, m->generation, request->session_generation}
            }
        };
        accumulate_damage(out_result, hit_monster, dmg, backstab);
    } else if (world_hit.hit) {
        pellet->surface_hit = world_hit;
    } else {
        pellet->surface_hit.position = ray3_at(ray, profile->range);
    }
    out_result->pellet_count += SIZE_ONE;
}

static EngineResult validate_shot_args(const FpsShotRequest *request, const FpsShotResult *out_result)
{
    if (request == NULL || out_result == NULL || request->player == NULL || request->weapons == NULL ||
        request->hospital == NULL || (request->monster_count > FPS_U32_ZERO && request->monsters == NULL) ||
        request->monster_count > FPS_MONSTER_MAX_COUNT || request->weapons->active_slot >= FPS_WEAPON_COUNT ||
        !isfinite(request->player->yaw_degrees) || !isfinite(request->player->pitch_degrees) ||
        !isfinite(request->player->position.x) || !isfinite(request->player->position.y) ||
        !isfinite(request->player->position.z) || !isfinite(request->elapsed_seconds)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_shot_execute(const FpsShotRequest *request, FpsShotResult *out_result)
{
    EngineResult status = validate_shot_args(request, out_result);
    if (status != ENGINE_RESULT_OK) { return status; }
    out_result->accepted = false;
    out_result->pellet_count = SIZE_ZERO;
    out_result->damage_count = SIZE_ZERO;
    FpsWeaponSlot *slot = &request->weapons->slots[request->weapons->active_slot];
    const FpsWeaponProfile *profile = &request->weapons->settings.weapons[request->weapons->active_slot];
    if (slot->is_reloading || slot->fire_timer > FPS_F32_ZERO) { return ENGINE_RESULT_OK; }
    bool knife = request->weapons->active_slot == FPS_WEAPON_KNIFE;
    if (!knife && (!slot->reload.has_magazine || slot->current_mag == FPS_U32_ZERO)) { return ENGINE_RESULT_OK; }
    if (out_result->pellet_capacity < profile->pellet_count || out_result->damage_capacity < request->monster_count) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    slot->fire_timer = profile->fire_interval_seconds;
    if (!knife) { slot->current_mag -= FPS_U32_ONE; }
    engine_result_ignore(fps_recoil_on_shot(&request->weapons->recoil, profile, request->weapons->active_slot, request->player));
    request->weapons->recoil_kick = request->weapons->recoil.pitch_degrees;
    out_result->accepted = true;
    out_result->shot_id = request->shot_id;
    out_result->weapon = request->weapons->active_slot;
    out_result->range = profile->range;
    if (knife) {
        engine_result_ignore(fps_melee_start_attack(&request->weapons->melee, &out_result->audio_event));
        engine_result_ignore(fps_viewmodel_anim_play(&request->weapons->vm_anim, FPS_VM_ANIM_STATE_SWING,
            FPS_WEAPON_KNIFE, profile->fire_interval_seconds));
    } else {
        engine_result_ignore(fps_viewmodel_anim_play(&request->weapons->vm_anim, FPS_VM_ANIM_STATE_FIRE,
            request->weapons->active_slot, FPS_VM_FIRE_DURATION_DEFAULT));
        static const uint32_t sounds[] = {FPS_AUDIO_EVENT_RIFLE_SHOT, FPS_AUDIO_EVENT_SMG_SHOT,
            FPS_AUDIO_EVENT_PISTOL_SHOT, FPS_AUDIO_EVENT_KNIFE_SLASH, FPS_AUDIO_EVENT_RIFLE_SHOT};
        out_result->audio_event = sounds[request->weapons->active_slot];
    }
    float yaw = math_deg_to_rad_f32(request->player->yaw_degrees + request->weapons->recoil.yaw_degrees);
    float pitch = math_deg_to_rad_f32(request->player->pitch_degrees + request->weapons->recoil.pitch_degrees);
    Vec3 cam_origin = request->player->position;
    cam_origin.y += request->player->current_eye_height;
    Vec3 cam_dir = vec3_create(sinf(yaw) * cosf(pitch), -sinf(pitch), cosf(yaw) * cosf(pitch));
    Ray3 cam_ray = ray3_create(cam_origin, cam_dir);
    Vec3 aim_point = {0};
    float aim_dist = FPS_F32_ZERO;
    int32_t aim_monster = FPS_TARGET_INDEX_NONE;
    Ray3AabbContact aim_contact = {0};
    bool aim_backstab = false;
    status = resolve_aim_point(request, cam_ray, profile->range, &aim_point, &aim_dist,
        &aim_monster, &aim_contact, &aim_backstab);
    if (status != ENGINE_RESULT_OK) { return status; }
    out_result->aim_direction = cam_dir;
    Vec3 muzzle = cam_origin;
    if (!knife) {
        FpsWeaponPoseRequest pose_req = {request->player, request->weapons, request->elapsed_seconds};
        FpsWeaponPose pose = {0};
        status = fps_weapon_pose_resolve(&pose_req, &pose);
        if (status != ENGINE_RESULT_OK) { return status; }
        muzzle = pose.muzzle;
    }
    out_result->muzzle_position = muzzle;
    Vec3 to_aim = vec3_sub(aim_point, muzzle);
    float to_aim_len = vec3_length(to_aim);
    Vec3 muzzle_dir = to_aim_len > MATH_EPSILON_F32 ? vec3_scale(to_aim, FPS_F32_ONE / to_aim_len) : cam_dir;
    Ray3 muzzle_ray = ray3_create(muzzle, muzzle_dir);
    FpsSurfaceHit cover = {0};
    status = fps_surface_query_ray(request->hospital, muzzle_ray, to_aim_len, &cover);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (cover.hit && cover.distance < to_aim_len - FPS_SHOT_AIM_CLEARANCE_EPSILON) {
        for (uint32_t p = FPS_U32_ZERO; p < profile->pellet_count; p += FPS_U32_ONE) {
            FpsPelletHit *pellet = &out_result->pellet_hits[out_result->pellet_count++];
            *pellet = (FpsPelletHit){.pellet_index = p, .ray = muzzle_ray, .surface_hit = cover, .monster_index = FPS_TARGET_INDEX_NONE};
        }
        return ENGINE_RESULT_OK;
    }
    Vec3 up_ref = fabsf(muzzle_dir.y) > FPS_SHOT_UP_REF_THRESHOLD ? vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE) : vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO);
    Vec3 right = vec3_normalize(vec3_cross(muzzle_dir, up_ref));
    Vec3 up = vec3_cross(right, muzzle_dir);
    float eff_spread_deg = fps_recoil_compute_effective_spread(&request->weapons->recoil, profile, request->player);
    float eff_spread_rad = math_deg_to_rad_f32(eff_spread_deg);
    Vec2 p0_off = fps_recoil_compute_pellet_spread_offset(request->shot_id, request->weapons->active_slot,
        FPS_U32_ZERO, profile->pellet_count, eff_spread_rad);
    if (profile->pellet_count > FPS_U32_ONE || (fabsf(p0_off.x) <= MATH_EPSILON_F32 && fabsf(p0_off.y) <= MATH_EPSILON_F32)) {
        if (aim_monster >= FPS_I32_ZERO) {
            const FpsMonster *m = &request->monsters[(uint32_t)aim_monster];
            uint32_t dmg = knife && aim_backstab ? profile->backstab_damage : profile->damage;
            FpsPelletHit *pellet = &out_result->pellet_hits[out_result->pellet_count++];
            *pellet = (FpsPelletHit){
                .pellet_index = FPS_U32_ZERO, .ray = muzzle_ray, .is_monster = true,
                .monster_index = aim_monster, .is_backstab = aim_backstab, .damage = dmg,
                .surface_hit = {.hit = true, .distance = to_aim_len, .position = aim_point,
                    .normal = aim_contact.normal, .surface = {.kind = FPS_SURFACE_NPC,
                        .material = FPS_MATERIAL_FLESH, .receiver = {FPS_SURFACE_NPC,
                            (uint32_t)aim_monster, m->generation, request->session_generation}}}};
            accumulate_damage(out_result, aim_monster, dmg, aim_backstab);
        } else {
            trace_single_pellet(request, profile, muzzle_ray, FPS_U32_ZERO, out_result);
        }
    } else {
        Vec3 p0_dir = compute_pellet_direction(muzzle_dir, right, up, request->shot_id, request->weapons->active_slot,
            FPS_U32_ZERO, profile->pellet_count, eff_spread_rad);
        trace_single_pellet(request, profile, ray3_create(muzzle, p0_dir), FPS_U32_ZERO, out_result);
    }
    for (uint32_t p = FPS_U32_ONE; p < profile->pellet_count; p += FPS_U32_ONE) {
        Vec3 pdir = compute_pellet_direction(muzzle_dir, right, up, request->shot_id, request->weapons->active_slot,
            p, profile->pellet_count, eff_spread_rad);
        trace_single_pellet(request, profile, ray3_create(muzzle, pdir), p, out_result);
    }
    if (knife && out_result->damage_count > SIZE_ZERO) {
        out_result->audio_event = FPS_AUDIO_EVENT_KNIFE_HIT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_shot_apply_to_game(FpsGame *game, const FpsShotResult *shot_result, FpsFeedbackWriter *feedback)
{
    if (game == NULL || shot_result == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!shot_result->accepted) { return ENGINE_RESULT_OK; }
    if (feedback != NULL) {
        engine_result_ignore(fps_feedback_emit_audio(feedback, shot_result->audio_event, shot_result->muzzle_position));
        FpsFeedbackEvent shot_ev = {
            .kind = FPS_FEEDBACK_SHOT, .shot_id = shot_result->shot_id, .weapon = shot_result->weapon,
            .origin = shot_result->muzzle_position,
            .position = vec3_add(shot_result->muzzle_position, vec3_scale(shot_result->aim_direction, shot_result->range))};
        engine_result_ignore(fps_feedback_emit(feedback, &shot_ev));
        for (size_t p = INDEX_FIRST; p < shot_result->pellet_count; p += INDEX_STEP) {
            const FpsPelletHit *hit = &shot_result->pellet_hits[p];
            if (!hit->surface_hit.hit) { continue; }
            FpsFeedbackEvent impact = {
                .kind = FPS_FEEDBACK_IMPACT, .shot_id = shot_result->shot_id, .weapon = shot_result->weapon,
                .position = hit->surface_hit.position, .normal = hit->surface_hit.normal,
                .material = (uint32_t)hit->surface_hit.surface.material, .target = hit->surface_hit.surface.receiver};
            engine_result_ignore(fps_feedback_emit(feedback, &impact));
        }
    }
    for (size_t m = INDEX_FIRST; m < shot_result->damage_count; m += INDEX_STEP) {
        const FpsDamageAccum *accum = &shot_result->monster_damages[m];
        if (accum->monster_index < FPS_I32_ZERO || (uint32_t)accum->monster_index >= game->monster_count) { continue; }
        FpsMonster *target = &game->monsters[(uint32_t)accum->monster_index];
        if (!target->is_active) { continue; }
        uint32_t hurt_audio = FPS_AUDIO_EVENT_NONE;
        engine_result_ignore(fps_monster_apply_damage(target, accum->total_damage, &hurt_audio));
        if (feedback != NULL) {
            if (hurt_audio != FPS_AUDIO_EVENT_NONE) {
                engine_result_ignore(fps_feedback_emit_audio(feedback, hurt_audio, target->position));
            }
            FpsFeedbackEvent dmg_ev = {
                .kind = FPS_FEEDBACK_DAMAGE, .shot_id = shot_result->shot_id, .weapon = shot_result->weapon,
                .target = (FpsObjectRef){FPS_SURFACE_NPC, (uint32_t)accum->monster_index, target->generation, game->session_generation},
                .position = target->position, .damage = accum->total_damage, .health = target->health,
                .killed = !target->is_active};
            engine_result_ignore(fps_feedback_emit(feedback, &dmg_ev));
        }
        if (!target->is_active && target->role != FPS_MONSTER_ROLE_TRAINING) {
            game->kill_count += FPS_U32_ONE;
            game->score += (target->monster_kind == FPS_MONSTER_TANK) ? FPS_SCORE_KILL_TANK :
                (accum->is_backstab ? FPS_SCORE_KILL_BACKSTAB : FPS_SCORE_KILL_NORMAL);
        }
    }
    return ENGINE_RESULT_OK;
}
