#include "game/dungeon_game.h"
#include <math.h>
#include <string.h>
#include "game/dungeon_combat.h"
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
    engine_result_ignore(dungeon_armor_init(&game->armor, DUNGEON_ARMOR_NONE));
    engine_result_ignore(dungeon_bow_init(&game->bow));
    engine_result_ignore(dungeon_chest_system_init(&game->chests));
    engine_result_ignore(dungeon_loot_system_init(&game->loot));
    engine_result_ignore(dungeon_wall_system_init(&game->walls));
    for (uint32_t ry = DUNGEON_U32_ZERO; ry < DUNGEON_GRID_HEIGHT; ry += DUNGEON_U32_ONE) {
        for (uint32_t rx = DUNGEON_U32_ZERO; rx < DUNGEON_GRID_WIDTH; rx += DUNGEON_U32_ONE) {
            uint32_t t = DUNGEON_TILE_WALL;
            if (dungeon_matrix_get(&game->matrix, rx, ry, &t) == ENGINE_RESULT_OK && t == DUNGEON_TILE_CHEST) {
                DungeonChest ch = {0};
                if (dungeon_chest_init(&ch, (int32_t)rx, (int32_t)ry, DUNGEON_CHEST_TYPE_WOODEN, false) == ENGINE_RESULT_OK) {
                    engine_result_ignore(dungeon_chest_system_add(&game->chests, &ch));
                }
            } else if (t == DUNGEON_TILE_WALL && rx > DUNGEON_U32_ZERO && (rx + DUNGEON_U32_ONE) < DUNGEON_GRID_WIDTH &&
                       ry > DUNGEON_U32_ZERO && (ry + DUNGEON_U32_ONE) < DUNGEON_GRID_HEIGHT &&
                       game->walls.count < DUNGEON_WALL_MAX_COUNT) {
                engine_result_ignore(dungeon_wall_system_add(&game->walls, rx, ry, false));
            }
        }
    }
    engine_result_ignore(dungeon_enemy_populate_from_gen(&game->enemies, &game->gen_result));
    engine_result_ignore(dungeon_minimap_init(&game->minimap, DUNGEON_MINIMAP_OFFSET_X, DUNGEON_MINIMAP_OFFSET_Y, DUNGEON_MINIMAP_PIXEL_SIZE));
    engine_result_ignore(dungeon_minimap_reveal_around(&game->minimap, game->gen_result.spawn_tile_x, game->gen_result.spawn_tile_y, DUNGEON_REVEAL_RADIUS));
    engine_result_ignore(dungeon_shake_init(&game->shake));
    engine_result_ignore(dungeon_particles_init(&game->particles));
    engine_result_ignore(dungeon_text_init(&game->texts));
    engine_result_ignore(dungeon_projectile_init(&game->projectiles));
    engine_result_ignore(dungeon_trap_pool_init(&game->traps));
    engine_result_ignore(dungeon_floor_init(&game->floor));
    return ENGINE_RESULT_OK;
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
        engine_result_ignore(dungeon_combat_apply_player_attack(game));
    }
    engine_result_ignore(dungeon_combat_update(game, delta_seconds));
    float enemy_damage = DUNGEON_F32_ZERO;
    engine_result_ignore(dungeon_enemy_update_ai(&game->enemies, &game->matrix, game->player.position, delta_seconds, &enemy_damage));
    if (enemy_damage > DUNGEON_F32_ZERO) {
        uint32_t mit_dmg = (uint32_t)enemy_damage;
        if (game->armor.type != DUNGEON_ARMOR_NONE &&
            dungeon_armor_mitigate(&game->armor, (uint32_t)enemy_damage, &mit_dmg) == ENGINE_RESULT_OK) {
            enemy_damage = (float)mit_dmg;
        }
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
                        uint32_t c_gold = DUNGEON_U32_ZERO, c_item = DUNGEON_U32_ZERO;
                        engine_result_ignore(dungeon_chest_system_open_at(&game->chests, (int32_t)check_col, (int32_t)check_row, true, &c_gold, &c_item));
                        engine_result_ignore(dungeon_matrix_set(&game->matrix, check_col, check_row, DUNGEON_TILE_FLOOR));
                        engine_result_ignore(dungeon_inventory_add_gold(&game->inventory, (c_gold > DUNGEON_U32_ZERO) ? c_gold : DUNGEON_CHEST_GOLD_AMOUNT));
                        engine_result_ignore(dungeon_inventory_add_item(&game->inventory, DUNGEON_ITEM_TYPE_POTION_HEALTH));
                        if ((uint32_t)game->armor.type + DUNGEON_U32_ONE < (uint32_t)DUNGEON_ARMOR_TYPE_COUNT) {
                            engine_result_ignore(dungeon_armor_init(&game->armor, (DungeonArmorType)((uint32_t)game->armor.type + DUNGEON_U32_ONE)));
                        }
                        return ENGINE_RESULT_OK;
                    }
                    if (tile_type == DUNGEON_TILE_EXIT) {
                        DungeonFloor saved_floor = game->floor;
                        DungeonInventory saved_inv = game->inventory;
                        DungeonArmor saved_armor = game->armor;
                        DungeonBow saved_bow = game->bow;
                        float saved_hp = game->player.health;
                        engine_result_ignore(dungeon_floor_advance(&saved_floor));
                        engine_result_ignore(dungeon_game_restart(game, game->playthrough_seed + DUNGEON_SIZE_ONE));
                        game->floor = saved_floor;
                        game->inventory = saved_inv;
                        game->armor = saved_armor;
                        game->bow = saved_bow;
                        game->player.health = saved_hp;
                        game->last_save.magic = DUNGEON_SAVE_MAGIC;
                        game->last_save.version = DUNGEON_SAVE_VERSION;
                        game->last_save.floor = game->floor.current_floor;
                        game->last_save.gold = game->inventory.gold;
                        game->last_save.weapon_tier = game->inventory.weapon.tier;
                        game->last_save.enchantment = game->inventory.weapon.enchantment;
                        game->last_save.player_health = game->player.health;
                        game->last_save.player_max_health = game->player.max_health;
                        size_t written = DUNGEON_SIZE_ZERO;
                        engine_result_ignore(dungeon_save_serialize(&game->last_save, game->save_buffer, sizeof(game->save_buffer), &written));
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
    return dungeon_combat_handle_input(game, input_state);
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

const DungeonFloor *dungeon_game_get_floor(const DungeonGame *game)
{
    return (game != NULL) ? &game->floor : NULL;
}

const DungeonShake *dungeon_game_get_shake(const DungeonGame *game)
{
    return (game != NULL) ? &game->shake : NULL;
}

const DungeonParticlePool *dungeon_game_get_particles(const DungeonGame *game)
{
    return (game != NULL) ? &game->particles : NULL;
}

const DungeonFloatingTextPool *dungeon_game_get_texts(const DungeonGame *game)
{
    return (game != NULL) ? &game->texts : NULL;
}

const DungeonProjectilePool *dungeon_game_get_projectiles(const DungeonGame *game)
{
    return (game != NULL) ? &game->projectiles : NULL;
}

const DungeonTrapPool *dungeon_game_get_traps(const DungeonGame *game)
{
    return (game != NULL) ? &game->traps : NULL;
}
