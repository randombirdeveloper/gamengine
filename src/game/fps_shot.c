#include "game/fps_shot.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"
#include "game/fps_combat.h"
#include "game/fps_game.h"
#include "game/fps_game_defs.h"
#include "game/fps_hit_zone.h"
#include "game/fps_hospital_props.h"
#include "game/fps_monster_defs.h"
#include "game/fps_recoil.h"
#include "game/fps_shot_defs.h"
#include "game/fps_weapon_defs.h"
#include "game/fps_weapon_pose.h"
#include "math/scalar_ops.h"

static void accumulate_damage(FpsShotResult *out_result, const FpsDamageAccumParam *param)
{
    for (size_t index = INDEX_FIRST; index < out_result->damage_count; index += INDEX_STEP) {
        if (out_result->monster_damages[index].monster_index == param->monster_index) {
            out_result->monster_damages[index].total_damage += param->damage;
            out_result->monster_damages[index].hit_count += U32_ONE;
            if (param->is_backstab) { out_result->monster_damages[index].is_backstab = true; }
            if (param->is_headshot) { out_result->monster_damages[index].is_headshot = true; }
            return;
        }
    }
    if (out_result->damage_count < out_result->damage_capacity) {
        out_result->monster_damages[out_result->damage_count++] = (FpsDamageAccum){
            .monster_index = param->monster_index, .target_generation = param->target_generation,
            .session_generation = param->session_generation, .total_damage = param->damage,
            .hit_count = U32_ONE, .is_backstab = param->is_backstab, .is_headshot = param->is_headshot};
    }
}

static void find_closest_monster_hit(
    const FpsShotRequest *request, Ray3 ray, float max_dist, FpsAimResult *out_hit)
{
    out_hit->monster_index = FPS_TARGET_INDEX_NONE;
    out_hit->distance = max_dist;
    out_hit->is_backstab = false;
    for (uint32_t i = FPS_U32_ZERO; i < request->monster_count; i += FPS_U32_ONE) {
        const FpsMonster *m = &request->monsters[i];
        if (!m->is_active) { continue; }
        Ray3AabbContact contact = {0};
        if (ray3_intersect_aabb_contact(ray, fps_combat_monster_bounds(m), true, &contact)) {
            float dist = (float)fmax(contact.entry, DOUBLE_ZERO);
            if (dist < out_hit->distance) {
                out_hit->distance = dist;
                out_hit->monster_index = (int32_t)i;
                out_hit->contact = contact;
                out_hit->is_backstab = fps_combat_monster_back_exposed(m, request->player->position);
            }
        }
    }
}

static EngineResult resolve_aim_point(
    const FpsShotRequest *request, Ray3 camera_ray, float range, FpsAimResult *out_aim)
{
    FpsSurfaceHit world_hit = {0};
    EngineResult status = fps_surface_query_ray(request->hospital, camera_ray, range, &world_hit);
    if (status != ENGINE_RESULT_OK) { return status; }
    float limit = world_hit.hit ? world_hit.distance : range;
    find_closest_monster_hit(request, camera_ray, limit, out_aim);
    out_aim->point = ray3_at(camera_ray, out_aim->distance);
    return ENGINE_RESULT_OK;
}

static Vec3 compute_pellet_direction(
    const FpsPelletBasis *basis, const FpsShotRequest *request, uint32_t index, uint32_t count)
{
    Vec2 offset = fps_recoil_compute_pellet_spread_offset(
        request->shot_id, request->weapons->active_slot, index, count, basis->eff_spread_rad);
    if (fabsf(offset.x) <= MATH_EPSILON_F32 && fabsf(offset.y) <= MATH_EPSILON_F32) {
        return basis->muzzle_dir;
    }
    Vec3 delta = vec3_add(vec3_scale(basis->right, offset.x), vec3_scale(basis->up, offset.y));
    return vec3_normalize(vec3_add(basis->muzzle_dir, delta));
}

static EngineResult trace_single_pellet(
    const FpsPelletTraceRequest *trace_req, FpsShotResult *out_result)
{
    const FpsShotRequest *request = trace_req->shot_request;
    const FpsWeaponProfile *profile = trace_req->profile;
    Ray3 ray = trace_req->ray;
    FpsSurfaceHit world_hit = {0};
    EngineResult status = fps_surface_query_ray(request->hospital, ray, profile->range, &world_hit);
    if (status != ENGINE_RESULT_OK) { return status; }
    float limit = world_hit.hit ? world_hit.distance : profile->range;
    FpsAimResult m_hit = {0};
    find_closest_monster_hit(request, ray, limit, &m_hit);
    FpsPelletHit *pellet = &out_result->pellet_hits[out_result->pellet_count];
    if (m_hit.monster_index >= FPS_I32_ZERO) {
        const FpsMonster *m = &request->monsters[(uint32_t)m_hit.monster_index];
        uint32_t dmg = m_hit.is_backstab ? profile->backstab_damage : profile->damage;
        Vec3 hit_pt = ray3_at(ray, m_hit.distance);
        uint32_t zone = FPS_HIT_ZONE_BODY;
        engine_result_ignore(fps_hit_zone_classify(fps_combat_monster_bounds(m), hit_pt, FPS_HIT_ZONE_DEFAULT_HEAD_FRACTION, &zone));
        bool is_head = (zone == FPS_HIT_ZONE_HEAD);
        if (is_head && request->weapons->active_slot == FPS_WEAPON_SNIPER) {
            dmg = (uint32_t)((float)dmg * FPS_HIT_ZONE_HEADSHOT_SCALE_DEFAULT);
        }
        *pellet = (FpsPelletHit){.pellet_index = trace_req->pellet_index, .ray = ray,
            .monster_index = m_hit.monster_index, .is_monster = true, .is_backstab = m_hit.is_backstab,
            .is_headshot = is_head, .damage = dmg, .surface_hit = {
                .hit = true, .distance = m_hit.distance, .position = hit_pt,
                .normal = m_hit.contact.normal, .surface = {
                    .kind = FPS_SURFACE_NPC, .material = FPS_MATERIAL_FLESH,
                    .receiver = {FPS_SURFACE_NPC, (uint32_t)m_hit.monster_index, m->generation, request->session_generation}
                }
            }
        };
        FpsDamageAccumParam param = {.monster_index = m_hit.monster_index, .target_generation = m->generation,
            .session_generation = request->session_generation, .damage = dmg,
            .is_backstab = m_hit.is_backstab, .is_headshot = is_head};
        accumulate_damage(out_result, &param);
    } else if (world_hit.hit) {
        *pellet = (FpsPelletHit){.pellet_index = trace_req->pellet_index, .ray = ray, .surface_hit = world_hit};
    } else {
        *pellet = (FpsPelletHit){.pellet_index = trace_req->pellet_index, .ray = ray,
            .surface_hit = {.position = ray3_at(ray, profile->range)}};
    }
    out_result->pellet_count += SIZE_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult validate_shot_args(
    const FpsShotRequest *request, const FpsShotResult *out_result, const FpsWeaponProfile *profile)
{
    if (request == NULL || out_result == NULL || request->player == NULL || request->weapons == NULL ||
        request->hospital == NULL || (request->monster_count > FPS_U32_ZERO && request->monsters == NULL) ||
        request->monster_count > FPS_MONSTER_MAX_COUNT || request->weapons->active_slot >= FPS_WEAPON_COUNT ||
        request->shot_id == UINT64_MAX || profile->range <= FPS_F32_ZERO || !isfinite(profile->range) ||
        !isfinite(request->player->yaw_degrees) || !isfinite(request->player->pitch_degrees) || !isfinite(request->elapsed_seconds) ||
        !isfinite(request->player->position.x) || !isfinite(request->player->position.y) || !isfinite(request->player->position.z) || !isfinite(request->player->current_eye_height)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (out_result->damage_capacity < (size_t)request->monster_count ||
        (request->weapons->active_slot != FPS_WEAPON_KNIFE &&
         out_result->pellet_capacity < (size_t)profile->pellet_count)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    if ((request->monster_count > FPS_U32_ZERO && out_result->monster_damages == NULL) ||
        (request->weapons->active_slot != FPS_WEAPON_KNIFE && profile->pellet_count > FPS_U32_ZERO &&
         out_result->pellet_hits == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_shot_execute(const FpsShotRequest *request, FpsShotResult *out_result)
{
    if (request == NULL || out_result == NULL || request->weapons == NULL ||
        request->weapons->active_slot >= FPS_WEAPON_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const FpsWeaponProfile *profile = &request->weapons->settings.weapons[request->weapons->active_slot];
    EngineResult status = validate_shot_args(request, out_result, profile);
    if (status != ENGINE_RESULT_OK) { return status; }
    out_result->accepted = false;
    out_result->pellet_count = SIZE_ZERO;
    out_result->damage_count = SIZE_ZERO;
    FpsWeaponSlot *slot = &request->weapons->slots[request->weapons->active_slot];
    if (slot->is_reloading || slot->fire_timer > FPS_F32_ZERO) { return ENGINE_RESULT_OK; }
    bool knife = request->weapons->active_slot == FPS_WEAPON_KNIFE;
    if (!knife && (!slot->reload.has_magazine || slot->current_mag == FPS_U32_ZERO)) {
        return ENGINE_RESULT_OK;
    }
    Quat recoil_q = quat_from_euler(math_deg_to_rad_f32(request->weapons->recoil.pitch_degrees), math_deg_to_rad_f32(request->weapons->recoil.yaw_degrees), FPS_F32_ZERO);
    Quat base_ori = (quat_length_sq(request->camera_orientation) > MATH_EPSILON_F32) ? request->camera_orientation :
        quat_from_euler(math_deg_to_rad_f32(request->player->pitch_degrees), math_deg_to_rad_f32(request->player->yaw_degrees), FPS_F32_ZERO);
    Vec3 cam_dir = quat_rotate_vec3(quat_normalize(quat_mul(base_ori, recoil_q)), vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    Vec3 cam_origin = vec3_create(request->player->position.x, request->player->position.y + request->player->current_eye_height, request->player->position.z);
    if (knife) {
        status = fps_melee_start_attack(&request->weapons->melee, &out_result->audio_event);
        if (status == ENGINE_RESULT_OK) {
            status = fps_viewmodel_anim_play(&request->weapons->vm_anim, FPS_VM_ANIM_STATE_SWING,
                FPS_WEAPON_KNIFE, profile->fire_interval_seconds);
        }
        if (status != ENGINE_RESULT_OK) { return status; }
        slot->fire_timer = profile->fire_interval_seconds;
        out_result->accepted = true;
        out_result->shot_id = request->shot_id;
        out_result->weapon = FPS_WEAPON_KNIFE;
        out_result->range = profile->range;
        out_result->aim_direction = cam_dir;
        out_result->muzzle_position = cam_origin;
        return ENGINE_RESULT_OK;
    }
    Ray3 cam_ray = ray3_create(cam_origin, cam_dir);
    FpsAimResult aim = {0};
    status = resolve_aim_point(request, cam_ray, profile->range, &aim);
    if (status != ENGINE_RESULT_OK) { return status; }
    FpsWeaponPoseRequest pose_req = {request->player, request->weapons, request->elapsed_seconds, FPS_F32_ZERO, request->camera_orientation};
    FpsWeaponPose pose = {0};
    status = fps_weapon_pose_resolve(&pose_req, &pose);
    if (status != ENGINE_RESULT_OK) { return status; }
    Vec3 to_aim = vec3_sub(aim.point, pose.muzzle);
    float to_aim_len = vec3_length(to_aim);
    Vec3 muzzle_dir = to_aim_len > MATH_EPSILON_F32 ? vec3_scale(to_aim, FPS_F32_ONE / to_aim_len) : cam_dir;
    Ray3 muzzle_ray = ray3_create(pose.muzzle, muzzle_dir);
    FpsSurfaceHit cover = {0};
    status = fps_surface_query_ray(request->hospital, muzzle_ray, to_aim_len, &cover);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (cover.hit && cover.distance < to_aim_len - FPS_SHOT_AIM_CLEARANCE_EPSILON) {
        for (uint32_t p = FPS_U32_ZERO; p < profile->pellet_count; p += FPS_U32_ONE) {
            FpsPelletHit *pellet = &out_result->pellet_hits[out_result->pellet_count++];
            *pellet = (FpsPelletHit){.pellet_index = p, .ray = muzzle_ray, .surface_hit = cover,
                .monster_index = FPS_TARGET_INDEX_NONE};
        }
    } else {
        Vec3 up_ref = fabsf(muzzle_dir.y) > FPS_SHOT_UP_REF_THRESHOLD ?
            vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE) : vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO);
        Vec3 right = vec3_normalize(vec3_cross(muzzle_dir, up_ref));
        Vec3 up = vec3_cross(right, muzzle_dir);
        float eff_spread_deg = fps_recoil_compute_effective_spread(&request->weapons->recoil, profile, request->player);
        FpsPelletBasis basis = {muzzle_dir, right, up, math_deg_to_rad_f32(eff_spread_deg)};
        for (uint32_t p = FPS_U32_ZERO; p < profile->pellet_count; p += FPS_U32_ONE) {
            Vec3 pdir = compute_pellet_direction(&basis, request, p, profile->pellet_count);
            FpsPelletTraceRequest trace_req = {request, profile, ray3_create(pose.muzzle, pdir), p};
            status = trace_single_pellet(&trace_req, out_result);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
    }
    slot->fire_timer = profile->fire_interval_seconds;
    slot->current_mag -= FPS_U32_ONE;
    status = fps_recoil_on_shot(&request->weapons->recoil, profile, request->weapons->active_slot, request->player);
    if (status == ENGINE_RESULT_OK) {
        request->weapons->recoil_kick = request->weapons->recoil.pitch_degrees;
        status = fps_viewmodel_anim_play(&request->weapons->vm_anim, FPS_VM_ANIM_STATE_FIRE,
            request->weapons->active_slot, FPS_VM_FIRE_DURATION_DEFAULT);
    }
    if (status != ENGINE_RESULT_OK) { return status; }
    static const uint32_t sounds[] = {FPS_AUDIO_EVENT_RIFLE_SHOT, FPS_AUDIO_EVENT_SMG_SHOT,
        FPS_AUDIO_EVENT_PISTOL_SHOT, FPS_AUDIO_EVENT_KNIFE_SLASH, FPS_AUDIO_EVENT_RIFLE_SHOT, FPS_AUDIO_EVENT_SNIPER_SHOT};
    out_result->audio_event = sounds[request->weapons->active_slot];
    out_result->accepted = true;
    out_result->shot_id = request->shot_id;
    out_result->weapon = request->weapons->active_slot;
    out_result->range = profile->range;
    out_result->aim_direction = cam_dir;
    out_result->muzzle_position = pose.muzzle;
    return ENGINE_RESULT_OK;
}

static EngineResult emit_feedback_events(const FpsShotResult *shot_result, FpsFeedbackWriter *feedback)
{
    EngineResult status = fps_feedback_emit_audio(feedback, shot_result->audio_event, shot_result->muzzle_position);
    if (status != ENGINE_RESULT_OK) { return status; }
    for (size_t p = INDEX_FIRST; p < shot_result->pellet_count; p += INDEX_STEP) {
        const FpsPelletHit *hit = &shot_result->pellet_hits[p];
        FpsFeedbackEvent ev = {.kind = FPS_FEEDBACK_SHOT, .shot_id = shot_result->shot_id,
            .weapon = shot_result->weapon, .origin = shot_result->muzzle_position,
            .position = hit->surface_hit.position, .normal = hit->surface_hit.normal,
            .material = (uint32_t)hit->surface_hit.surface.material, .target = hit->surface_hit.surface.receiver};
        status = fps_feedback_emit(feedback, &ev);
        if (status != ENGINE_RESULT_OK) { return status; }
        if (hit->surface_hit.hit) {
            ev.kind = FPS_FEEDBACK_IMPACT;
            ev.origin = vec3_zero();
            status = fps_feedback_emit(feedback, &ev);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_shot_apply_to_game(FpsGame *game, const FpsShotResult *shot_result, FpsFeedbackWriter *feedback)
{
    if (game == NULL || shot_result == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!shot_result->accepted || shot_result->shot_id <= game->last_applied_shot_id) { return ENGINE_RESULT_OK; }
    game->last_applied_shot_id = shot_result->shot_id;
    if (feedback != NULL) {
        EngineResult status = emit_feedback_events(shot_result, feedback);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    uint32_t wp_dmg = (shot_result->weapon < FPS_WEAPON_COUNT) ?
        game->weapons.settings.weapons[shot_result->weapon].damage : FPS_U32_ONE;
    for (size_t p = INDEX_FIRST; p < shot_result->pellet_count; p += INDEX_STEP) {
        const FpsPelletHit *hit = &shot_result->pellet_hits[p];
        if (!hit->is_monster && hit->surface_hit.hit && hit->surface_hit.surface.kind == FPS_SURFACE_PROP) {
            engine_result_ignore(fps_hospital_damage_prop(&game->hospital, hit->surface_hit.surface.receiver.index, wp_dmg, NULL));
        }
    }
    for (size_t m = INDEX_FIRST; m < shot_result->damage_count; m += INDEX_STEP) {
        const FpsDamageAccum *accum = &shot_result->monster_damages[m];
        if (accum->monster_index < FPS_I32_ZERO || (uint32_t)accum->monster_index >= game->monster_count) { continue; }
        const FpsMonster *target = &game->monsters[(uint32_t)accum->monster_index];
        FpsDamageRequest dmg_req = {.source_id = shot_result->shot_id, .weapon = shot_result->weapon,
            .monster_index = (uint32_t)accum->monster_index, .target_generation = accum->target_generation,
            .session_generation = accum->session_generation, .damage = accum->total_damage,
            .is_backstab = accum->is_backstab, .is_headshot = accum->is_headshot, .hit_position = target->position,
            .hit_normal = vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO)};
        EngineResult status = fps_combat_apply_damage(game, &dmg_req, feedback);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}
