#include "game/test_dungeon_scene_bridge.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/engine_subsystems.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_game.h"
#include "game/dungeon_scene_bridge.h"
#include "game/dungeon_scene_bridge_defs.h"
#include "game/test_dungeon_scene_bridge_defs.h"
#include "math/transform3d.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "renderer/core/camera_defs.h"
#include "renderer/passes_2d/sprite_component.h"

static void test_bridge_invalid_args(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, dungeon_scene_bridge_apply_text(NULL, TEST_BRIDGE_JSON_SAMPLE, strlen(TEST_BRIDGE_JSON_SAMPLE)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    DungeonGame *game = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_BRIDGE_SEED, &game));
    TEST_CHECK_RESULT(ctx, dungeon_scene_bridge_apply_text(game, NULL, strlen(TEST_BRIDGE_JSON_SAMPLE)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_scene_bridge_apply_text(game, TEST_BRIDGE_JSON_SAMPLE, SIZE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_scene_bridge_load_vfs(NULL, NULL, string_view_empty(), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
}

static void test_bridge_apply_scene_json(TestCaseContext *ctx)
{
    DungeonGame *game = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_BRIDGE_SEED, &game));
    TEST_CHECK_NOT_NULL(ctx, game);

    size_t json_len = strlen(TEST_BRIDGE_JSON_SAMPLE);
    TEST_CHECK_OK(ctx, dungeon_scene_bridge_apply_text(game, TEST_BRIDGE_JSON_SAMPLE, json_len));

    TEST_CHECK_FLOAT_NEAR(ctx, game->player.position.x, DUNGEON_SCENE_CENTER_X + TEST_BRIDGE_HERO_POS_X, TEST_BRIDGE_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, game->player.position.y, DUNGEON_SCENE_CENTER_Y - TEST_BRIDGE_HERO_POS_Y, TEST_BRIDGE_EPSILON);
    TEST_CHECK_FALSE(ctx, dungeon_matrix_is_solid_at_world(&game->matrix, game->player.position.x, game->player.position.y));
    TEST_CHECK_U32_EQ(ctx, game->state, DUNGEON_STATE_PLAYING);
    TEST_CHECK_U32_EQ(ctx, game->enemies.enemy_count, DUNGEON_SCENE_U32_THREE);
    TEST_CHECK_U32_EQ(ctx, game->traps.trap_count, DUNGEON_SCENE_U32_ONE);

    DungeonGame *game_b = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_BRIDGE_SEED_ALT, &game_b));
    TEST_CHECK_OK(ctx, dungeon_scene_bridge_apply_text(game, TEST_BRIDGE_JSON_PROC_DUNGEON, strlen(TEST_BRIDGE_JSON_PROC_DUNGEON)));
    TEST_CHECK_OK(ctx, dungeon_scene_bridge_apply_text(game_b, TEST_BRIDGE_JSON_TILEMAP_DUNGEON, strlen(TEST_BRIDGE_JSON_TILEMAP_DUNGEON)));
    TEST_CHECK_TRUE(ctx, game->gen_result.room_count >= DUNGEON_ROOM_MIN_COUNT);
    TEST_CHECK_TRUE(ctx, game_b->gen_result.room_count >= DUNGEON_ROOM_MIN_COUNT);
    TEST_CHECK_TRUE(ctx, game->gen_result.spawn_tile_x != game_b->gen_result.spawn_tile_x || game->gen_result.spawn_tile_y != game_b->gen_result.spawn_tile_y);

    TEST_CHECK_OK(ctx, dungeon_game_destroy(game_b));
    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
}

static void test_bridge_populate_ecs(TestCaseContext *ctx)
{
    EngineSubsystems sub = {0};
    bool is_dungeon = false;
    TEST_CHECK_OK(ctx, engine_subsystems_init(&sub, ctx->allocator, NULL));
    TEST_CHECK_OK(ctx, dungeon_scene_bridge_populate_ecs(&sub.ecs, sub.transform_type, sub.sprite_type, TEST_BRIDGE_JSON_SAMPLE, strlen(TEST_BRIDGE_JSON_SAMPLE), &is_dungeon));
    TEST_CHECK_SIZE_EQ(ctx, ecs_world_entity_count(&sub.ecs), TEST_BRIDGE_EXPECTED_ENTITIES);

    EntityId cam_id = { .index = U32_ZERO, .generation = sub.ecs.entity_pool.generations[INDEX_FIRST] };
    const CameraComponent *cam = (const CameraComponent *)ecs_world_get(&sub.ecs, cam_id, sub.camera_type);
    TEST_CHECK_NOT_NULL(ctx, cam);
    if (cam != NULL) {
        TEST_CHECK_U32_EQ(ctx, (uint32_t)cam->projection_type, (uint32_t)CAMERA_PROJECTION_PERSPECTIVE);
        TEST_CHECK_FLOAT_NEAR(ctx, cam->fov_y_degrees, TEST_BRIDGE_CAM_FOV, TEST_BRIDGE_EPSILON);
    }

    EntityId hero_id = { .index = U32_ONE, .generation = sub.ecs.entity_pool.generations[INDEX_SECOND] };
    const RigidBody2DComponent *rb = (const RigidBody2DComponent *)ecs_world_get(&sub.ecs, hero_id, sub.rb2d_type);
    const Collider2DComponent *col = (const Collider2DComponent *)ecs_world_get(&sub.ecs, hero_id, sub.col2d_type);
    const Sprite2DComponent *sp = (const Sprite2DComponent *)ecs_world_get(&sub.ecs, hero_id, sub.sprite_type);
    TEST_CHECK_NOT_NULL(ctx, rb);
    TEST_CHECK_NOT_NULL(ctx, col);
    TEST_CHECK_NOT_NULL(ctx, sp);
    if (rb != NULL) {
        TEST_CHECK_U32_EQ(ctx, (uint32_t)rb->type, (uint32_t)BODY_TYPE_2D_DYNAMIC);
        TEST_CHECK_FLOAT_NEAR(ctx, rb->mass, TEST_BRIDGE_HERO_MASS, TEST_BRIDGE_EPSILON);
        TEST_CHECK_TRUE(ctx, rb->is_player);
        TEST_CHECK_FALSE(ctx, rb->is_enemy);
    }
    if (col != NULL) {
        TEST_CHECK_U32_EQ(ctx, (uint32_t)col->shape_type, (uint32_t)COLLIDER_SHAPE_2D_BOX);
    }
    if (sp != NULL) {
        TEST_CHECK_TRUE(ctx, sp->visible);
    }
    TEST_CHECK_OK(ctx, engine_subsystems_cleanup(&sub));
}

static const TestCaseDesc k_bridge_cases[] = {
    {TEST_BRIDGE_CASE_INVALID, test_bridge_invalid_args},
    {TEST_BRIDGE_CASE_APPLY, test_bridge_apply_scene_json},
    {TEST_BRIDGE_CASE_POPULATE_ECS, test_bridge_populate_ecs}};

void test_dungeon_scene_bridge_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_BRIDGE_SUITE_NAME;
    suite.cases = k_bridge_cases;
    suite.case_count = sizeof(k_bridge_cases) / sizeof(k_bridge_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
