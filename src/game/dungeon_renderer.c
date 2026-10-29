#include "game/dungeon_renderer.h"
#include <math.h>
#include <string.h>
#include "game/dungeon_tile.h"

EngineResult dungeon_renderer_init(DungeonRenderer *renderer, Allocator *allocator)
{
    if (renderer == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(renderer, (int)DUNGEON_U32_ZERO, sizeof(DungeonRenderer));
    renderer->allocator = allocator;
    renderer->total_elapsed_seconds = DUNGEON_F32_ZERO;
    renderer->rendered_primitive_count = DUNGEON_U32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_renderer_cleanup(DungeonRenderer *renderer)
{
    if (renderer == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(renderer, (int)DUNGEON_U32_ZERO, sizeof(DungeonRenderer));
    return ENGINE_RESULT_OK;
}

static void render_map_tiles(DungeonRenderer *renderer, const DungeonGame *game, Debug2DPass *debug_pass)
{
    Vec2 half_tile = vec2_create(DUNGEON_TILE_HALF_SIZE_PIXELS, DUNGEON_TILE_HALF_SIZE_PIXELS);
    for (uint32_t row = DUNGEON_U32_ZERO; row < DUNGEON_GRID_HEIGHT; row += DUNGEON_U32_ONE) {
        for (uint32_t col = DUNGEON_U32_ZERO; col < DUNGEON_GRID_WIDTH; col += DUNGEON_U32_ONE) {
            uint32_t tile_type = DUNGEON_TILE_EMPTY;
            if (dungeon_matrix_get(&game->matrix, col, row, &tile_type) != ENGINE_RESULT_OK) {
                continue;
            }
            if (tile_type == DUNGEON_TILE_EMPTY) {
                continue;
            }
            float world_x = DUNGEON_F32_ZERO;
            float world_y = DUNGEON_F32_ZERO;
            engine_result_ignore(dungeon_matrix_tile_to_world(col, row, &world_x, &world_y));
            Vec3 tile_pos = vec3_create(world_x, world_y, DUNGEON_F32_ZERO);
            Vec4 tile_color = dungeon_tile_get_color(tile_type);
            engine_result_ignore(debug_2d_pass_add_box(debug_pass, tile_pos, half_tile, tile_color));
            renderer->rendered_primitive_count += DUNGEON_U32_ONE;
        }
    }
}

static void render_player_and_weapon(DungeonRenderer *renderer, const DungeonGame *game, Debug2DPass *debug_pass)
{
    Vec2 player_size = vec2_create(DUNGEON_PLAYER_RADIUS, DUNGEON_PLAYER_RADIUS);
    Vec4 player_color = vec4_create(DUNGEON_COLOR_PLAYER_R, DUNGEON_COLOR_PLAYER_G, DUNGEON_COLOR_PLAYER_B, DUNGEON_COLOR_PLAYER_A);
    engine_result_ignore(debug_2d_pass_add_box(debug_pass, game->player.position, player_size, player_color));
    renderer->rendered_primitive_count += DUNGEON_U32_ONE;

    float pulse_phase = sinf(renderer->total_elapsed_seconds * DUNGEON_RENDER_PULSE_FREQ);
    float pulse_scale = DUNGEON_RENDER_PULSE_BASE + (DUNGEON_RENDER_PULSE_AMP * pulse_phase);
    float glow_radius = game->inventory.weapon.reach * pulse_scale;
    Vec4 glow_color = dungeon_weapon_get_glow_color(&game->inventory.weapon);
    engine_result_ignore(debug_2d_pass_add_circle(debug_pass, game->player.position, glow_radius, glow_color));
    renderer->rendered_primitive_count += DUNGEON_U32_ONE;

    if (game->player.is_attacking) {
        Vec3 attack_center;
        float attack_radius = DUNGEON_F32_ZERO;
        engine_result_ignore(dungeon_player_get_attack_hitbox(&game->player, game->inventory.weapon.reach, &attack_center, &attack_radius));
        engine_result_ignore(debug_2d_pass_add_circle(debug_pass, attack_center, attack_radius, glow_color));
        renderer->rendered_primitive_count += DUNGEON_U32_ONE;
    }
}

static void render_enemies(DungeonRenderer *renderer, const DungeonGame *game, Debug2DPass *debug_pass)
{
    Vec2 enemy_size = vec2_create(DUNGEON_TILE_HALF_SIZE_PIXELS * DUNGEON_F32_HALF, DUNGEON_TILE_HALF_SIZE_PIXELS * DUNGEON_F32_HALF);
    Vec2 boss_size = vec2_create(DUNGEON_TILE_HALF_SIZE_PIXELS, DUNGEON_TILE_HALF_SIZE_PIXELS);

    for (uint32_t enemy_idx = DUNGEON_U32_ZERO; enemy_idx < game->enemies.enemy_count; enemy_idx += DUNGEON_U32_ONE) {
        const DungeonEnemy *enemy = &game->enemies.enemies[enemy_idx];
        if (!enemy->is_alive) {
            continue;
        }
        if (enemy->type == DUNGEON_ENEMY_TYPE_BOSS) {
            Vec4 boss_color = vec4_create(DUNGEON_COLOR_BOSS_R, DUNGEON_COLOR_BOSS_G, DUNGEON_COLOR_BOSS_B, DUNGEON_COLOR_BOSS_A);
            engine_result_ignore(debug_2d_pass_add_box(debug_pass, enemy->position, boss_size, boss_color));
            engine_result_ignore(debug_2d_pass_add_circle(debug_pass, enemy->position, DUNGEON_ENEMY_BOSS_ATTACK_RADIUS, boss_color));
            renderer->rendered_primitive_count += DUNGEON_U32_TWO;
        } else {
            Vec4 enemy_color = vec4_create(DUNGEON_COLOR_ENEMY_R, DUNGEON_COLOR_ENEMY_G, DUNGEON_COLOR_ENEMY_B, DUNGEON_COLOR_ENEMY_A);
            engine_result_ignore(debug_2d_pass_add_box(debug_pass, enemy->position, enemy_size, enemy_color));
            renderer->rendered_primitive_count += DUNGEON_U32_ONE;
        }
    }
}

static void render_minimap(DungeonRenderer *renderer, const DungeonGame *game, Debug2DPass *debug_pass)
{
    Vec3 map_pos = vec3_create(game->minimap.screen_x, game->minimap.screen_y, DUNGEON_F32_ZERO);
    Vec2 map_ext = vec2_create(game->minimap.size_pixels * DUNGEON_F32_HALF, game->minimap.size_pixels * DUNGEON_F32_HALF);
    Vec4 border_col = vec4_create(DUNGEON_COLOR_BRICK_R, DUNGEON_COLOR_BRICK_G, DUNGEON_COLOR_BRICK_B, DUNGEON_MINIMAP_ALPHA);
    engine_result_ignore(debug_2d_pass_add_box(debug_pass, map_pos, map_ext, border_col));
    renderer->rendered_primitive_count += DUNGEON_U32_ONE;

    Vec2 player_screen;
    if (dungeon_minimap_world_to_screen(&game->minimap, game->player.position.x, game->player.position.y, &player_screen) == ENGINE_RESULT_OK) {
        Vec3 screen_pos = vec3_create(player_screen.x, player_screen.y, DUNGEON_F32_ZERO);
        Vec4 green_col = vec4_create(DUNGEON_COLOR_PLAYER_R, DUNGEON_COLOR_PLAYER_G, DUNGEON_COLOR_PLAYER_B, DUNGEON_F32_ONE);
        engine_result_ignore(debug_2d_pass_add_circle(debug_pass, screen_pos, DUNGEON_MINIMAP_MARKER_PLAYER, green_col));
        renderer->rendered_primitive_count += DUNGEON_U32_ONE;
    }
    for (uint32_t enemy_idx = DUNGEON_U32_ZERO; enemy_idx < game->enemies.enemy_count; enemy_idx += DUNGEON_U32_ONE) {
        const DungeonEnemy *enemy = &game->enemies.enemies[enemy_idx];
        if (!enemy->is_alive) {
            continue;
        }
        Vec2 enemy_screen;
        if (dungeon_minimap_world_to_screen(&game->minimap, enemy->position.x, enemy->position.y, &enemy_screen) == ENGINE_RESULT_OK) {
            Vec3 marker_pos = vec3_create(enemy_screen.x, enemy_screen.y, DUNGEON_F32_ZERO);
            if (enemy->type == DUNGEON_ENEMY_TYPE_BOSS) {
                Vec4 boss_marker_col = vec4_create(DUNGEON_COLOR_BOSS_R, DUNGEON_COLOR_BOSS_G, DUNGEON_COLOR_BOSS_B, DUNGEON_F32_ONE);
                engine_result_ignore(debug_2d_pass_add_circle(debug_pass, marker_pos, DUNGEON_MINIMAP_MARKER_BOSS, boss_marker_col));
            } else {
                Vec4 enemy_marker_col = vec4_create(DUNGEON_COLOR_ENEMY_R, DUNGEON_COLOR_ENEMY_G, DUNGEON_COLOR_ENEMY_B, DUNGEON_F32_ONE);
                engine_result_ignore(debug_2d_pass_add_circle(debug_pass, marker_pos, DUNGEON_MINIMAP_MARKER_ENEMY, enemy_marker_col));
            }
            renderer->rendered_primitive_count += DUNGEON_U32_ONE;
        }
    }
}

EngineResult dungeon_renderer_draw(
    DungeonRenderer *renderer,
    const DungeonGame *game,
    Debug2DPass *debug_pass,
    float delta_seconds)
{
    if (renderer == NULL || game == NULL || debug_pass == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    renderer->total_elapsed_seconds += delta_seconds;
    renderer->rendered_primitive_count = DUNGEON_U32_ZERO;

    render_map_tiles(renderer, game, debug_pass);
    render_player_and_weapon(renderer, game, debug_pass);
    render_enemies(renderer, game, debug_pass);
    render_minimap(renderer, game, debug_pass);
    return ENGINE_RESULT_OK;
}

uint32_t dungeon_renderer_get_primitive_count(const DungeonRenderer *renderer)
{
    return (renderer != NULL) ? renderer->rendered_primitive_count : DUNGEON_U32_ZERO;
}
