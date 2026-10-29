#include "game/dungeon_game.h"
#include <math.h>
#include <string.h>
#include "game/dungeon_tile.h"
#include "platform/platform_defs.h"

EngineResult dungeon_game_create(
    Allocator *allocator,
    uint64_t seed,
    DungeonGame **out_game)
{
    if (allocator == NULL || out_game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_game = NULL;
    DungeonGame *game = NULL;
    EngineResult status = allocator_alloc_zeroed(allocator, sizeof(DungeonGame), _Alignof(DungeonGame), (void **)&game);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    game->allocator = allocator;
    status = dungeon_menu_create(allocator, &game->menu);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, game, sizeof(DungeonGame)));
        return status;
    }
    status = dungeon_game_restart(game, seed);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(dungeon_menu_destroy(game->menu));
        engine_result_ignore(allocator_free(allocator, game, sizeof(DungeonGame)));
        return status;
    }
    *out_game = game;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_game_destroy(DungeonGame *game)
{
    if (game == NULL || game->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *allocator = game->allocator;
    if (game->menu != NULL) {
        engine_result_ignore(dungeon_menu_destroy(game->menu));
    }
    return allocator_free(allocator, game, sizeof(DungeonGame));
}

EngineResult dungeon_game_restart(DungeonGame *game, uint64_t new_seed)
{
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    game->playthrough_seed = new_seed;
    game->state = DUNGEON_STATE_PLAYING;
    game->victory_timer = DUNGEON_F32_ZERO;
    if (game->menu != NULL) {
        dungeon_menu_close(game->menu);
    }

    DungeonGenConfig gen_config = dungeon_gen_config_default();
    gen_config.seed = new_seed;
    EngineResult status = dungeon_gen_execute(&game->matrix, &gen_config, &game->gen_result);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    float spawn_x = DUNGEON_F32_ZERO;
    float spawn_y = DUNGEON_F32_ZERO;
    engine_result_ignore(dungeon_matrix_tile_to_world(game->gen_result.spawn_tile_x, game->gen_result.spawn_tile_y, &spawn_x, &spawn_y));
    Vec3 spawn_pos = vec3_create(spawn_x, spawn_y, DUNGEON_F32_ZERO);

    engine_result_ignore(dungeon_player_init(&game->player, spawn_pos));
    engine_result_ignore(dungeon_inventory_init(&game->inventory));
    engine_result_ignore(dungeon_enemy_populate_from_gen(&game->enemies, &game->gen_result));
    engine_result_ignore(dungeon_minimap_init(&game->minimap, DUNGEON_MINIMAP_OFFSET_X, DUNGEON_MINIMAP_OFFSET_Y, DUNGEON_MINIMAP_PIXEL_SIZE));
    engine_result_ignore(dungeon_minimap_reveal_around(&game->minimap, game->gen_result.spawn_tile_x, game->gen_result.spawn_tile_y, DUNGEON_REVEAL_RADIUS));
    return ENGINE_RESULT_OK;
}

static void apply_player_combat(DungeonGame *game)
{
    Vec3 hitbox_center;
    float hitbox_radius = DUNGEON_F32_ZERO;
    engine_result_ignore(dungeon_player_get_attack_hitbox(&game->player, game->inventory.weapon.reach, &hitbox_center, &hitbox_radius));
    float total_damage = dungeon_weapon_get_total_damage(&game->inventory.weapon);

    for (uint32_t enemy_idx = DUNGEON_U32_ZERO; enemy_idx < game->enemies.enemy_count; enemy_idx += DUNGEON_U32_ONE) {
        DungeonEnemy *enemy = &game->enemies.enemies[enemy_idx];
        if (!enemy->is_alive) {
            continue;
        }
        float diff_x = enemy->position.x - hitbox_center.x;
        float diff_y = enemy->position.y - hitbox_center.y;
        float distance = sqrtf((diff_x * diff_x) + (diff_y * diff_y));
        if (distance <= hitbox_radius + DUNGEON_ENEMY_ATTACK_RADIUS) {
            uint32_t gold_drop = DUNGEON_U32_ZERO;
            uint32_t rune_drop = DUNGEON_ITEM_TYPE_NONE;
            engine_result_ignore(dungeon_enemy_take_damage(&game->enemies, enemy_idx, total_damage, &gold_drop, &rune_drop));
            if (gold_drop > DUNGEON_U32_ZERO) {
                engine_result_ignore(dungeon_inventory_add_gold(&game->inventory, gold_drop));
            }
            if (rune_drop != DUNGEON_ITEM_TYPE_NONE) {
                engine_result_ignore(dungeon_inventory_add_item(&game->inventory, rune_drop));
            }
        }
    }
}

EngineResult dungeon_game_update(DungeonGame *game, float delta_seconds)
{
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (game->menu != NULL && dungeon_menu_is_restart_requested(game->menu)) {
        dungeon_menu_clear_restart_requested(game->menu);
        return dungeon_game_restart(game, game->playthrough_seed + DUNGEON_SIZE_ONE);
    }
    if (game->menu != NULL && dungeon_menu_is_open(game->menu)) {
        return ENGINE_RESULT_OK;
    }
    if (game->state != DUNGEON_STATE_PLAYING) {
        return ENGINE_RESULT_OK;
    }
    bool was_attacking = game->player.is_attacking;
    engine_result_ignore(dungeon_player_update(&game->player, delta_seconds));
    if (game->player.is_attacking && !was_attacking) {
        apply_player_combat(game);
    }
    float enemy_damage = DUNGEON_F32_ZERO;
    engine_result_ignore(dungeon_enemy_update_ai(&game->enemies, &game->matrix, game->player.position, delta_seconds, &enemy_damage));
    if (enemy_damage > DUNGEON_F32_ZERO) {
        engine_result_ignore(dungeon_player_take_damage(&game->player, enemy_damage));
        if (game->player.health <= DUNGEON_F32_ZERO) {
            game->state = DUNGEON_STATE_GAME_OVER;
            return ENGINE_RESULT_OK;
        }
    }
    if (!game->enemies.boss_alive) {
        game->state = DUNGEON_STATE_VICTORY;
    }
    uint32_t tile_x = DUNGEON_U32_ZERO;
    uint32_t tile_y = DUNGEON_U32_ZERO;
    if (dungeon_matrix_world_to_tile(game->player.position.x, game->player.position.y, &tile_x, &tile_y) == ENGINE_RESULT_OK) {
        engine_result_ignore(dungeon_minimap_reveal_around(&game->minimap, tile_x, tile_y, DUNGEON_REVEAL_RADIUS));
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_game_interact(DungeonGame *game)
{
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t tile_x = DUNGEON_U32_ZERO;
    uint32_t tile_y = DUNGEON_U32_ZERO;
    if (dungeon_matrix_world_to_tile(game->player.position.x, game->player.position.y, &tile_x, &tile_y) == ENGINE_RESULT_OK) {
        for (int32_t row_offset = DUNGEON_OFFSET_MINUS_ONE; row_offset <= DUNGEON_OFFSET_PLUS_ONE; row_offset += DUNGEON_OFFSET_STEP) {
            for (int32_t col_offset = DUNGEON_OFFSET_MINUS_ONE; col_offset <= DUNGEON_OFFSET_PLUS_ONE; col_offset += DUNGEON_OFFSET_STEP) {
                uint32_t check_col = (uint32_t)((int32_t)tile_x + col_offset);
                uint32_t check_row = (uint32_t)((int32_t)tile_y + row_offset);
                uint32_t tile_type = DUNGEON_TILE_WALL;
                if (dungeon_matrix_get(&game->matrix, check_col, check_row, &tile_type) == ENGINE_RESULT_OK) {
                    if (tile_type == DUNGEON_TILE_CHEST) {
                        engine_result_ignore(dungeon_matrix_set(&game->matrix, check_col, check_row, DUNGEON_TILE_FLOOR));
                        engine_result_ignore(dungeon_inventory_add_gold(&game->inventory, DUNGEON_CHEST_GOLD_AMOUNT));
                        engine_result_ignore(dungeon_inventory_add_item(&game->inventory, DUNGEON_ITEM_TYPE_POTION_HEALTH));
                        return ENGINE_RESULT_OK;
                    }
                }
            }
        }
    }
    if (dungeon_weapon_can_upgrade(&game->inventory.weapon, game->inventory.gold)) {
        return dungeon_inventory_upgrade_weapon(&game->inventory);
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_game_handle_input(DungeonGame *game, const InputDeviceState *input_state)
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

    if (input_device_is_key_pressed(input_state, PLATFORM_SCANCODE_SPACE) || input_device_is_mouse_pressed(input_state, PLATFORM_MOUSE_BUTTON_LEFT)) {
        engine_result_ignore(dungeon_player_start_attack(&game->player));
        apply_player_combat(game);
    }
    if (input_device_is_key_pressed(input_state, PLATFORM_SCANCODE_E) || input_device_is_key_pressed(input_state, PLATFORM_SCANCODE_U)) {
        engine_result_ignore(dungeon_game_interact(game));
    }
    for (uint32_t slot_idx = DUNGEON_U32_ZERO; slot_idx < DUNGEON_U32_FIVE; slot_idx += DUNGEON_U32_ONE) {
        PlatformScancode scancode = (PlatformScancode)((uint32_t)PLATFORM_SCANCODE_1 + slot_idx);
        if (input_device_is_key_pressed(input_state, scancode)) {
            float heal = DUNGEON_F32_ZERO;
            uint32_t enchant = DUNGEON_ENCHANT_NONE;
            if (dungeon_inventory_use_item(&game->inventory, slot_idx, &heal, &enchant) == ENGINE_RESULT_OK) {
                if (heal > DUNGEON_F32_ZERO) {
                    engine_result_ignore(dungeon_player_heal(&game->player, heal));
                }
            }
        }
    }
    return ENGINE_RESULT_OK;
}

uint32_t dungeon_game_get_state(const DungeonGame *game)
{
    return (game != NULL) ? game->state : DUNGEON_STATE_GAME_OVER;
}

const DungeonPlayer *dungeon_game_get_player(const DungeonGame *game)
{
    return (game != NULL) ? &game->player : NULL;
}

const DungeonMatrix *dungeon_game_get_matrix(const DungeonGame *game)
{
    return (game != NULL) ? &game->matrix : NULL;
}

const DungeonEnemyPool *dungeon_game_get_enemies(const DungeonGame *game)
{
    return (game != NULL) ? &game->enemies : NULL;
}

const DungeonMinimap *dungeon_game_get_minimap(const DungeonGame *game)
{
    return (game != NULL) ? &game->minimap : NULL;
}

const DungeonInventory *dungeon_game_get_inventory(const DungeonGame *game)
{
    return (game != NULL) ? &game->inventory : NULL;
}

DungeonMenu *dungeon_game_get_menu(DungeonGame *game)
{
    return (game != NULL) ? game->menu : NULL;
}

const DungeonMenu *dungeon_game_get_menu_const(const DungeonGame *game)
{
    return (game != NULL) ? game->menu : NULL;
}

bool dungeon_game_is_paused(const DungeonGame *game)
{
    return (game != NULL) && (game->menu != NULL) && dungeon_menu_is_open(game->menu);
}
