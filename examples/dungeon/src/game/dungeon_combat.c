#include "game/dungeon_combat.h"
#include <math.h>
#include "game/dungeon_defs.h"
#include "game/dungeon_weapon.h"
#include "platform/platform_defs.h"

EngineResult dungeon_combat_apply_player_attack(DungeonGame *game)
{
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 hitbox_center;
    float hitbox_radius = DUNGEON_F32_ZERO;
    engine_result_ignore(dungeon_player_get_attack_hitbox(&game->player, game->inventory.weapon.reach, &hitbox_center, &hitbox_radius));
    float total_damage = dungeon_weapon_get_total_damage(&game->inventory.weapon);
    float combo_mult = (game->player.combo_count == DUNGEON_COMBO_STEP_FINISHER) ? DUNGEON_COMBO_MULT_FINISHER :
                       (game->player.combo_count == DUNGEON_COMBO_STEP_SECOND) ? DUNGEON_COMBO_MULT_SECOND : DUNGEON_COMBO_MULT_FIRST;
    total_damage *= combo_mult;
    uint32_t text_color = (game->player.combo_count == DUNGEON_COMBO_STEP_FINISHER) ? DUNGEON_HEX_TEXT_CRIT : DUNGEON_HEX_TEXT_DAMAGE;

    for (uint32_t i = DUNGEON_U32_ZERO; i < game->enemies.enemy_count; ++i) {
        DungeonEnemy *enemy = &game->enemies.enemies[i];
        if (!enemy->is_alive) {
            continue;
        }
        float diff_x = enemy->position.x - hitbox_center.x;
        float diff_y = enemy->position.y - hitbox_center.y;
        float dist = sqrtf((diff_x * diff_x) + (diff_y * diff_y));
        if (dist <= hitbox_radius + DUNGEON_ENEMY_ATTACK_RADIUS) {
            uint32_t gold_drop = DUNGEON_U32_ZERO;
            uint32_t rune_drop = DUNGEON_ITEM_TYPE_NONE;
            engine_result_ignore(dungeon_enemy_take_damage(&game->enemies, i, total_damage, &gold_drop, &rune_drop));
            engine_result_ignore(dungeon_text_spawn(&game->texts, enemy->position.x, enemy->position.y, (uint32_t)total_damage, text_color));
            engine_result_ignore(dungeon_particles_emit_burst(&game->particles, enemy->position.x, enemy->position.y, DUNGEON_COMBAT_BURST_HIT_COUNT, DUNGEON_HEX_PARTICLE_BLOOD, DUNGEON_COMBAT_BURST_SPEED, DUNGEON_COMBAT_BURST_LIFE));
            engine_result_ignore(dungeon_shake_add_trauma(&game->shake, DUNGEON_SHAKE_TRAUMA_LIGHT));

            if (!enemy->is_alive) {
                engine_result_ignore(dungeon_particles_emit_burst(&game->particles, enemy->position.x, enemy->position.y, DUNGEON_COMBAT_BURST_KILL_COUNT, DUNGEON_HEX_PARTICLE_SPARK, DUNGEON_COMBAT_BURST_KILL_SPEED, DUNGEON_COMBAT_BURST_KILL_LIFE));
                engine_result_ignore(dungeon_shake_add_trauma(&game->shake, DUNGEON_SHAKE_TRAUMA_MEDIUM));
                engine_result_ignore(dungeon_loot_system_spawn(&game->loot, enemy->position.x, enemy->position.y, DUNGEON_LOOT_TYPE_ARROWS, DUNGEON_U32_ONE));
            }
            if (gold_drop > DUNGEON_U32_ZERO) {
                engine_result_ignore(dungeon_inventory_add_gold(&game->inventory, gold_drop));
                engine_result_ignore(dungeon_text_spawn(&game->texts, enemy->position.x + DUNGEON_COMBAT_GOLD_TEXT_OFFSET, enemy->position.y - DUNGEON_COMBAT_GOLD_TEXT_OFFSET, gold_drop, DUNGEON_HEX_TEXT_GOLD));
            }
            if (rune_drop != DUNGEON_ITEM_TYPE_NONE) {
                engine_result_ignore(dungeon_inventory_add_item(&game->inventory, rune_drop));
            }
        }
    }
    uint32_t hit_tx = DUNGEON_U32_ZERO, hit_ty = DUNGEON_U32_ZERO;
    if (dungeon_matrix_world_to_tile(hitbox_center.x, hitbox_center.y, &hit_tx, &hit_ty) == ENGINE_RESULT_OK) {
        bool wall_destroyed = false;
        if (dungeon_wall_system_hit(&game->walls, hit_tx, hit_ty, &wall_destroyed) == ENGINE_RESULT_OK && wall_destroyed) {
            engine_result_ignore(dungeon_matrix_set(&game->matrix, hit_tx, hit_ty, DUNGEON_TILE_FLOOR));
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_combat_apply_player_shoot(DungeonGame *game)
{
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float dir_x = DUNGEON_F32_ZERO;
    float dir_y = DUNGEON_F32_ZERO;
    if (game->player.facing_direction == DUNGEON_DIR_EAST) {
        dir_x = DUNGEON_F32_ONE;
    } else if (game->player.facing_direction == DUNGEON_DIR_WEST) {
        dir_x = DUNGEON_COMBAT_F32_NEG_ONE;
    } else if (game->player.facing_direction == DUNGEON_DIR_SOUTH) {
        dir_y = DUNGEON_F32_ONE;
    } else {
        dir_y = DUNGEON_COMBAT_F32_NEG_ONE;
    }
    if (dungeon_bow_can_fire(&game->bow)) {
        engine_result_ignore(dungeon_bow_fire(&game->bow, game->player.position.x, game->player.position.y, dir_x, dir_y, true));
    }
    float dmg = dungeon_weapon_get_total_damage(&game->inventory.weapon) * DUNGEON_COMBAT_SHOOT_SCALE;
    engine_result_ignore(dungeon_projectile_spawn(
        &game->projectiles,
        game->player.position.x,
        game->player.position.y,
        dir_x,
        dir_y,
        DUNGEON_PROJECTILE_SPEED_ARROW,
        dmg,
        DUNGEON_PROJECTILE_OWNER_PLAYER,
        DUNGEON_PROJECTILE_TYPE_ARROW));
    engine_result_ignore(dungeon_particles_emit_burst(&game->particles, game->player.position.x, game->player.position.y, DUNGEON_COMBAT_BURST_PROJECTILE_COUNT, DUNGEON_HEX_PARTICLE_SPARK, DUNGEON_COMBAT_BURST_PROJ_SPEED, DUNGEON_COMBAT_BURST_PROJ_LIFE));
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_combat_update(DungeonGame *game, float delta_seconds)
{
    if (game == NULL || delta_seconds < DUNGEON_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    engine_result_ignore(dungeon_shake_update(&game->shake, delta_seconds));
    engine_result_ignore(dungeon_particles_update(&game->particles, delta_seconds));
    engine_result_ignore(dungeon_text_update(&game->texts, delta_seconds));
    engine_result_ignore(dungeon_projectile_update(&game->projectiles, &game->matrix, delta_seconds));
    engine_result_ignore(dungeon_bow_update(&game->bow, delta_seconds));
    engine_result_ignore(dungeon_loot_system_update(&game->loot, delta_seconds));
    uint32_t l_gold = DUNGEON_U32_ZERO, l_pots = DUNGEON_U32_ZERO, l_arr = DUNGEON_U32_ZERO;
    if (dungeon_loot_system_collect_near(&game->loot, game->player.position.x, game->player.position.y,
            DUNGEON_LOOT_PICKUP_RADIUS, &l_gold, &l_pots, &l_arr) == ENGINE_RESULT_OK) {
        if (l_gold > DUNGEON_U32_ZERO) { engine_result_ignore(dungeon_inventory_add_gold(&game->inventory, l_gold)); }
        for (uint32_t p = DUNGEON_U32_ZERO; p < l_pots; p += DUNGEON_U32_ONE) {
            engine_result_ignore(dungeon_inventory_add_item(&game->inventory, DUNGEON_ITEM_TYPE_POTION_HEALTH));
        }
        if (l_arr > DUNGEON_U32_ZERO) { engine_result_ignore(dungeon_bow_add_ammo(&game->bow, l_arr)); }
    }
    engine_result_ignore(dungeon_trap_update(&game->traps, delta_seconds));

    for (uint32_t i = DUNGEON_U32_ZERO; i < game->enemies.enemy_count; ++i) {
        DungeonEnemy *enemy = &game->enemies.enemies[i];
        if (!enemy->is_alive) {
            continue;
        }
        float proj_damage = DUNGEON_F32_ZERO;
        engine_result_ignore(dungeon_projectile_check_hit(&game->projectiles, enemy->position.x, enemy->position.y, DUNGEON_ENEMY_ATTACK_RADIUS, DUNGEON_U32_ZERO, &proj_damage));
        if (proj_damage > DUNGEON_F32_ZERO) {
            uint32_t gold_drop = DUNGEON_U32_ZERO;
            uint32_t rune_drop = DUNGEON_ITEM_TYPE_NONE;
            engine_result_ignore(dungeon_enemy_take_damage(&game->enemies, i, proj_damage, &gold_drop, &rune_drop));
            engine_result_ignore(dungeon_text_spawn(&game->texts, enemy->position.x, enemy->position.y, (uint32_t)proj_damage, DUNGEON_HEX_TEXT_DAMAGE));
            engine_result_ignore(dungeon_particles_emit_burst(&game->particles, enemy->position.x, enemy->position.y, DUNGEON_COMBAT_BURST_HIT_COUNT, DUNGEON_HEX_PARTICLE_BLOOD, DUNGEON_COMBAT_BURST_SPEED, DUNGEON_COMBAT_BURST_LIFE));
            engine_result_ignore(dungeon_shake_add_trauma(&game->shake, DUNGEON_SHAKE_TRAUMA_LIGHT));
            if (gold_drop > DUNGEON_U32_ZERO) {
                engine_result_ignore(dungeon_inventory_add_gold(&game->inventory, gold_drop));
            }
        }
    }

    float trap_damage = DUNGEON_F32_ZERO;
    engine_result_ignore(dungeon_trap_check_trigger(&game->traps, game->player.position.x, game->player.position.y, &trap_damage));
    if (trap_damage > DUNGEON_F32_ZERO) {
        engine_result_ignore(dungeon_player_take_damage(&game->player, trap_damage));
        engine_result_ignore(dungeon_text_spawn(&game->texts, game->player.position.x, game->player.position.y, (uint32_t)trap_damage, DUNGEON_HEX_TEXT_DAMAGE));
        engine_result_ignore(dungeon_particles_emit_burst(&game->particles, game->player.position.x, game->player.position.y, DUNGEON_COMBAT_BURST_TRAP_COUNT, DUNGEON_HEX_PARTICLE_BLOOD, DUNGEON_COMBAT_BURST_TRAP_SPEED, DUNGEON_COMBAT_BURST_LIFE));
        engine_result_ignore(dungeon_shake_add_trauma(&game->shake, DUNGEON_SHAKE_TRAUMA_MEDIUM));
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_combat_handle_input(DungeonGame *game, const InputDeviceState *input_state)
{
    if (game == NULL || input_state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (game->menu != NULL && dungeon_menu_is_open(game->menu)) {
        return ENGINE_RESULT_OK;
    }
    if (input_device_is_key_pressed(input_state, PLATFORM_SCANCODE_R)) {
        return dungeon_game_restart(game, game->playthrough_seed + DUNGEON_SIZE_ONE);
    }
    if (input_device_is_key_pressed(input_state, PLATFORM_SCANCODE_I) || input_device_is_key_pressed(input_state, PLATFORM_SCANCODE_TAB)) {
        game->state = (game->state == DUNGEON_STATE_PLAYING) ? DUNGEON_STATE_INVENTORY : DUNGEON_STATE_PLAYING;
    }
    if (game->state != DUNGEON_STATE_PLAYING) {
        return ENGINE_RESULT_OK;
    }
    float axis_x = DUNGEON_F32_ZERO;
    float axis_y = DUNGEON_F32_ZERO;
    if (input_device_is_key_down(input_state, PLATFORM_SCANCODE_D) || input_device_is_key_down(input_state, PLATFORM_SCANCODE_RIGHT)) {
        axis_x += DUNGEON_F32_ONE;
    }
    if (input_device_is_key_down(input_state, PLATFORM_SCANCODE_A) || input_device_is_key_down(input_state, PLATFORM_SCANCODE_LEFT)) {
        axis_x -= DUNGEON_F32_ONE;
    }
    if (input_device_is_key_down(input_state, PLATFORM_SCANCODE_S) || input_device_is_key_down(input_state, PLATFORM_SCANCODE_DOWN)) {
        axis_y += DUNGEON_F32_ONE;
    }
    if (input_device_is_key_down(input_state, PLATFORM_SCANCODE_W) || input_device_is_key_down(input_state, PLATFORM_SCANCODE_UP)) {
        axis_y -= DUNGEON_F32_ONE;
    }
    engine_result_ignore(dungeon_player_move(&game->player, &game->matrix, axis_x, axis_y, DUNGEON_FIXED_DT_F32));

    if (input_device_is_key_pressed(input_state, PLATFORM_SCANCODE_SPACE) ||
        input_device_is_mouse_pressed(input_state, PLATFORM_MOUSE_BUTTON_LEFT)) {
        engine_result_ignore(dungeon_player_start_attack(&game->player));
        if (game->inventory.weapon.tier == DUNGEON_WEAPON_TIER_DAGGER) {
            game->player.attack_cooldown = DUNGEON_PLAYER_COOLDOWN_DAGGER;
            game->player.swing_timer = DUNGEON_PLAYER_SWING_DAGGER;
        }
        engine_result_ignore(dungeon_combat_apply_player_attack(game));
    }
    if (input_device_is_key_pressed(input_state, PLATFORM_SCANCODE_LSHIFT)) {
        engine_result_ignore(dungeon_player_dash(&game->player));
    }
    if (input_device_is_key_pressed(input_state, PLATFORM_SCANCODE_F)) {
        engine_result_ignore(dungeon_combat_apply_player_shoot(game));
    }
    if (input_device_is_key_pressed(input_state, PLATFORM_SCANCODE_E) || input_device_is_key_pressed(input_state, PLATFORM_SCANCODE_U)) {
        engine_result_ignore(dungeon_game_interact(game));
    }
    for (uint32_t slot = DUNGEON_U32_ZERO; slot < DUNGEON_U32_FIVE; slot += DUNGEON_U32_ONE) {
        PlatformScancode scancode = (PlatformScancode)((uint32_t)PLATFORM_SCANCODE_1 + slot);
        if (input_device_is_key_pressed(input_state, scancode)) {
            float heal = DUNGEON_F32_ZERO;
            uint32_t enchant = DUNGEON_ENCHANT_NONE;
            if (dungeon_inventory_use_item(&game->inventory, slot, &heal, &enchant) == ENGINE_RESULT_OK) {
                if (heal > DUNGEON_F32_ZERO) {
                    engine_result_ignore(dungeon_player_heal(&game->player, heal));
                }
            }
        }
    }
    return ENGINE_RESULT_OK;
}
