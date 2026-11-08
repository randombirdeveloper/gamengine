#include "game/fps_game_item_actions.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_game.h"
#include "game/fps_build_placement.h"
#include "game/fps_build_fragments.h"
#include "game/fps_game_items_defs.h"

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
    engine_result_ignore(fps_build_fragments_step(&game->build_walls, delta_time));
    bool trick_playing = (game->weapons.vm_anim.is_playing && game->weapons.vm_anim.state == FPS_VM_ANIM_STATE_TRICK);
    bool hand_busy = game->interaction.active_hand_action != FPS_HAND_ACTION_NONE ||
        game->weapons.slots[game->weapons.active_slot].is_reloading || trick_playing;
    if (!input->aim_held && !input->aim_pressed_edge) { game->build_walls.placement_aim_blocked = false; }
    bool thrown = false;
    EngineResult status = ENGINE_RESULT_OK;
    if (!hand_busy && input->aim_pressed_edge && game->throwables.inventory[FPS_THROWABLE_KIND_ROCK] > U32_ZERO) {
        game->build_walls.placement_aim_blocked = true;
        status = fps_build_placement_try(game, &thrown);
    } else if (!hand_busy && input->throw_grenade) {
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
        engine_result_ignore(fps_tutorial_dismiss_active(&game->progression.tutorials));
        engine_result_ignore(fps_progression_record_resource_used(&game->progression, false));
    }
    FpsThrowableExplosionBatch explosions = {0};
    if (status == ENGINE_RESULT_OK) {
        check_kinetic_monster_contacts(game, delta_time);
        status = fps_throwables_step_walls(&game->throwables, &game->hospital, &game->build_walls, delta_time, &explosions);
    }
    for (uint32_t index = FPS_U32_ZERO; status == ENGINE_RESULT_OK && index < explosions.count; index += FPS_U32_ONE) {
        const FpsThrowableExplosion *explosion = &explosions.entries[index];
        status = fps_game_items_apply_explosion(game, explosion, feedback);
        if (status == ENGINE_RESULT_OK) {
            status = fps_throwables_acknowledge(&game->throwables, explosion);
        }
    }
    return status;
}
