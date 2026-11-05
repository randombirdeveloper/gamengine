#include "game/fps_game_items.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"
#include "game/fps_combat.h"
#include "game/fps_game.h"
#include "game/fps_game_items_defs.h"
#include "game/fps_surface_query.h"
#include "math/ray3.h"
#include "math/scalar_ops.h"

static bool line_visible(const FpsHospital *hospital, Vec3 origin, Vec3 target)
{
    Vec3 delta = vec3_sub(target, origin);
    float distance = vec3_length(delta);
    if (distance <= FPS_F32_ZERO) { return true; }
    FpsSurfaceHit hit = {0};
    EngineResult status = fps_surface_query_ray(hospital, ray3_create(origin, delta), distance, &hit);
    return status == ENGINE_RESULT_OK && (!hit.hit || hit.distance >= distance - FPS_THROWABLE_COLLISION_EPSILON);
}

static EngineResult apply_grenade(
    FpsGame *game, const FpsThrowableExplosion *explosion, FpsFeedbackWriter *feedback)
{
    for (uint32_t index = FPS_U32_ZERO; index < game->monster_count; index += FPS_U32_ONE) {
        FpsMonster *monster = &game->monsters[index];
        float distance = vec3_distance(explosion->position, monster->position);
        if (!monster->is_active || distance > explosion->radius ||
            !line_visible(&game->hospital, explosion->position, monster->position)) { continue; }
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
    if (player_distance <= explosion->radius && line_visible(&game->hospital, explosion->position, game->player.position)) {
        float ratio = math_clamp_f32(FPS_F32_ONE - player_distance / explosion->radius, FPS_F32_ZERO, FPS_F32_ONE);
        uint32_t raw = (uint32_t)((float)explosion->damage * ratio);
        uint32_t defense = FPS_U32_ZERO;
        uint32_t taken = FPS_U32_ZERO;
        EngineResult status = fps_equipment_get_total_defense(&game->equipment, &defense);
        if (status == ENGINE_RESULT_OK && raw > FPS_U32_ZERO) {
            status = fps_player_apply_damage(&game->player, raw, defense, &taken);
        }
        if (status != ENGINE_RESULT_OK) { return status; }
        if (game->player.health == FPS_U32_ZERO) { game->is_game_over = true; }
    }
    return ENGINE_RESULT_OK;
}

static void apply_flash(FpsGame *game, const FpsThrowableExplosion *explosion)
{
    Vec3 eye = game->player.position;
    eye.y += game->player.current_eye_height;
    float distance = vec3_distance(explosion->position, eye);
    if (distance > explosion->radius || !line_visible(&game->hospital, explosion->position, eye)) { return; }
    float strength = math_clamp_f32(FPS_F32_ONE - distance / explosion->radius, FPS_F32_ZERO, FPS_F32_ONE);
    if (strength > game->throwables.flash_alpha) { game->throwables.flash_alpha = strength; }
}

EngineResult fps_game_items_step_actions(
    FpsGame *game, const FpsGameInput *input, float delta_time, FpsFeedbackWriter *feedback)
{
    if (game == NULL || input == NULL || !isfinite(delta_time) || delta_time < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!game->has_interaction_tuning) { return ENGINE_RESULT_OK; }
    bool hand_busy = game->interaction.active_hand_action != FPS_HAND_ACTION_NONE ||
        game->weapons.slots[game->weapons.active_slot].is_reloading;
    bool thrown = false;
    EngineResult status = ENGINE_RESULT_OK;
    if (!hand_busy && input->throw_grenade) {
        status = fps_throwables_throw(&game->throwables, &game->player, FPS_THROWABLE_KIND_GRENADE, &thrown);
    } else if (!hand_busy && input->throw_flash) {
        status = fps_throwables_throw(&game->throwables, &game->player, FPS_THROWABLE_KIND_FLASH, &thrown);
    } else if (!hand_busy && input->weapon_trick) {
        status = fps_viewmodel_anim_play(&game->weapons.vm_anim, FPS_VM_ANIM_STATE_TRICK,
            game->weapons.active_slot, game->interaction_tuning.weapon_trick_seconds);
    }
    FpsThrowableExplosionBatch explosions = {0};
    if (status == ENGINE_RESULT_OK) {
        status = fps_throwables_step(&game->throwables, &game->hospital, delta_time, &explosions);
    }
    for (uint32_t index = FPS_U32_ZERO; status == ENGINE_RESULT_OK && index < explosions.count; index += FPS_U32_ONE) {
        const FpsThrowableExplosion *explosion = &explosions.entries[index];
        if (explosion->kind == FPS_THROWABLE_KIND_GRENADE) {
            status = apply_grenade(game, explosion, feedback);
        } else {
            apply_flash(game, explosion);
        }
    }
    return status;
}

EngineResult fps_game_items_step_pickups(
    FpsGame *game, bool interact_down, FpsFeedbackWriter *feedback)
{
    if (game == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!game->has_interaction_tuning) { return ENGINE_RESULT_OK; }
    if (game->interaction.current_focus.has_focus) {
        game->weapon_pickups.interact_held = interact_down;
        return ENGINE_RESULT_OK;
    }
    FpsInteractionFocus focus = {0};
    EngineResult status = fps_weapon_pickups_evaluate(&game->weapon_pickups, &game->player, &game->hospital, &focus);
    if (status != ENGINE_RESULT_OK || !focus.has_focus) {
        game->weapon_pickups.interact_held = interact_down;
        return status;
    }
    game->interaction.current_focus = focus;
    status = fps_interaction_tooltip_format(&focus, NULL, NULL, &game->interaction.tooltip);
    bool taken = false;
    if (status == ENGINE_RESULT_OK) {
        status = fps_weapon_pickups_interact(&game->weapon_pickups, &game->weapons,
            focus.target_index, interact_down, &taken);
    }
    if (status == ENGINE_RESULT_OK && taken && feedback != NULL) {
        status = fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_EQUIP, game->player.position);
    }
    if (status == ENGINE_RESULT_OK && taken) {
        game->interaction.current_focus = (FpsInteractionFocus)CORE_ZERO_INIT;
        game->interaction.tooltip = (FpsInteractionTooltip)CORE_ZERO_INIT;
    }
    return status;
}
