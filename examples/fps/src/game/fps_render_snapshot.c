#include "game/fps_render_snapshot.h"
#include "math/scalar_ops.h"

EngineResult fps_render_snapshot_capture(const FpsGame *game, FpsRenderSnapshot *out_snapshot)
{
    if (game == NULL || out_snapshot == NULL || game->monster_count > FPS_MONSTER_MAX_COUNT ||
        game->weapons.active_slot >= FPS_WEAPON_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsRenderSnapshot snapshot = {0};
    snapshot.player = game->player;
    snapshot.energy = game->energy;
    snapshot.energy_maximum = game->interaction_tuning.energy.maximum;
    snapshot.binoculars = game->binoculars;
    snapshot.weapons = game->weapons;
    snapshot.hospital = game->hospital;
    snapshot.graffiti = game->graffiti;
    snapshot.room_lights = game->room_lights;
    snapshot.build_walls = game->build_walls;
    snapshot.focus = game->interaction.current_focus;
    snapshot.tooltip = game->interaction.tooltip;
    snapshot.throwables = game->throwables;
    snapshot.weapon_pickups = game->weapon_pickups;
    snapshot.flash_alpha = game->throwables.flash_alpha;
    snapshot.scare_vignette_alpha = game->scare_director.vignette_alpha;
    if (game->interaction.gurney.phase != FPS_GURNEY_PHASE_STANDING) {
        snapshot.camera_orientation = game->interaction.gurney.camera_orientation;
    } else {
        float yaw_rad = math_deg_to_rad_f32(game->player.yaw_degrees);
        float pitch_rad = math_deg_to_rad_f32(game->player.pitch_degrees);
        snapshot.camera_orientation = quat_from_euler(pitch_rad, yaw_rad, FPS_F32_ZERO);
    }
    float hand_lower = game->interaction.hand.weapon_lower_weight;
    float gurney_lower = game->interaction.gurney.viewmodel_lower_weight;
    if (fps_gurney_mobility_blocks_actions(&game->gurney_mobility)) { gurney_lower = FPS_F32_ONE; }
    snapshot.viewmodel_lower_weight = (hand_lower > gurney_lower) ? hand_lower : gurney_lower;
    snapshot.gurney_phase = (uint32_t)game->interaction.gurney.phase;
    const FpsHandInteraction *hand = &game->interaction.hand;
    snapshot.hand_interaction = (FpsRenderHandInteraction){
        .phase = hand->phase,
        .target_kind = (uint32_t)hand->target_kind,
        .target_index = hand->target_index,
        .target_generation = hand->target_generation,
        .phase_timer = hand->phase_timer,
        .phase_duration = hand->phase_duration,
        .ik_weight = hand->ik_weight,
        .handle_world_target = hand->handle_world_target,
        .handle_world_rotation = hand->handle_world_rotation,
        .ik_result = hand->ik_result,
        .has_active_target = hand->has_active_target,
        .grasp_latched = hand->grasp_latched
    };
    for (uint32_t index = FPS_U32_ZERO; index < game->monster_count; index += FPS_U32_ONE) {
        const FpsMonster *monster = &game->monsters[index];
        snapshot.monsters[index] = (FpsRenderMonster){monster->generation, monster->monster_kind,
            monster->role, monster->position, monster->yaw_degrees, monster->health, monster->max_health, monster->is_active, monster->anim_ctrl};
    }
    snapshot.monster_count = game->monster_count;
    snapshot.kill_count = game->kill_count;
    snapshot.score = game->score;
    snapshot.elapsed_seconds = game->elapsed_seconds;
    snapshot.is_game_over = game->is_game_over;
    snapshot.is_victory = game->is_victory;
    snapshot.is_paused = game->is_paused;
    snapshot.flashlight_enabled = game->flashlight_enabled;
    snapshot.minimap_hidden = game->minimap_hidden;
    snapshot.is_carrying_cube = game->throwables.inventory[FPS_THROWABLE_KIND_ROCK] > FPS_U32_ZERO;
    for (uint32_t i = FPS_U32_ZERO; i < game->physical_carrying.count; i += FPS_U32_ONE) {
        if (game->physical_carrying.objects[i].is_valid &&
            game->physical_carrying.objects[i].carrier_actor_id != FPS_PHYSICAL_ACTOR_NONE) {
            snapshot.is_carrying_cube = true;
        }
    }
    snapshot.tutorials = game->progression.tutorials;
    uint32_t active_obj_id = fps_objective_manager_get_active_id(&game->progression.objectives);
    if (active_obj_id != FPS_U32_ZERO) {
        engine_result_ignore(fps_objective_manager_get_state(&game->progression.objectives, active_obj_id, &snapshot.active_objective));
    }
    snapshot.tick = game->tick;
    snapshot.session_generation = game->session_generation;
    *out_snapshot = snapshot;
    return ENGINE_RESULT_OK;
}
