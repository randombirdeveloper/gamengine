#include "game/fps_shot_apply.h"
#include "game/fps_ceiling_light.h"
#include "core/core_defs.h"
#include "game/fps_combat.h"
#include "game/fps_game.h"
#include "game/fps_hospital_props.h"
#include "game/fps_shot_defs.h"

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

EngineResult fps_shot_apply_execute(FpsGame *game, const FpsShotResult *shot_result, FpsFeedbackWriter *feedback)
{
    if (game == NULL || shot_result == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!shot_result->accepted || shot_result->shot_id <= game->last_applied_shot_id) { return ENGINE_RESULT_OK; }
    game->last_applied_shot_id = shot_result->shot_id;
    bool frenzy_triggered = false;
    engine_result_ignore(fps_noise_field_add_shot(
        &game->noise_field, shot_result->weapon, shot_result->muzzle_position, &frenzy_triggered));
    engine_result_ignore(fps_progression_record_shot(
        &game->progression, shot_result->damage_count > SIZE_ZERO));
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
        float wall_dist = FPS_F32_ZERO;
        uint32_t wall_idx = U32_ZERO;
        float ray_limit = hit->surface_hit.hit ? hit->surface_hit.distance : shot_result->range;
        if (fps_build_wall_raycast(&game->build_walls, hit->ray, ray_limit, &wall_dist, &wall_idx) == ENGINE_RESULT_OK) {
            bool destroyed = false;
            engine_result_ignore(fps_build_wall_apply_damage(&game->build_walls, wall_idx, wp_dmg, &destroyed));
            if (destroyed) {
                game->hospital.nav_revision += FPS_U32_ONE;
            }
        } else if (!hit->is_monster && hit->surface_hit.hit && hit->surface_hit.surface.kind == FPS_SURFACE_LIGHT) {
            EngineResult status = fps_ceiling_light_break(&game->room_lights, hit->surface_hit.surface.receiver.index);
            if (status != ENGINE_RESULT_OK) { return status; }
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
