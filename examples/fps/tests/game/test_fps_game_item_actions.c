#include "game/test_fps_game_item_actions.h"
#include <math.h>
#include <string.h>
#include "vfs/vfs_backend_mock.h"
#include "game/test_fps_interaction_tuning_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "fixtures/fixture_fps_game.h"
#include "game/fps_game_item_actions.h"
#include "game/test_fps_tactical_defs.h"
#include "game/test_fps_game_item_actions_defs.h"

static void test_behavior(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    VfsContext vfs = {0};
    VfsBackendMock *backend = NULL;
    TEST_CHECK_OK(context, vfs_context_create(context->allocator, &vfs));
    TEST_CHECK_OK(context, vfs_backend_mock_create(context->allocator, false, &backend));
    TEST_CHECK_OK(context, vfs_context_mount(&vfs, string_view_from_cstr(TEST_FPS_TUNING_SCHEME),
        I32_ZERO, vfs_backend_mock_as_backend(backend), true));
    const char *config = TEST_FPS_TUNING_VALID;
    TEST_CHECK_OK(context, vfs_backend_mock_put_file(backend, string_view_from_cstr(TEST_FPS_TUNING_PATH),
        (ByteSpan){(const uint8_t *)config, strlen(config)}, U64_ZERO));
    TEST_CHECK_OK(context, fps_interaction_tuning_load(context->allocator, &vfs, &game->interaction_tuning));
    TEST_CHECK_OK(context, vfs_context_destroy(&vfs));
    game->has_interaction_tuning = true;
    TEST_CHECK_OK(context, fps_throwables_init(&game->throwables, &game->interaction_tuning.throwable));
    game->build_walls.placement_distance = TEST_TACTICAL_DISTANCE;
    game->player.position = game->hospital.rooms[U32_ZERO].center;
    game->player.position.y = FPS_F32_ZERO;
    game->player.yaw_degrees = FPS_F32_ZERO;
    game->player.pitch_degrees = FPS_F32_ZERO;
    game->throwables.inventory[FPS_THROWABLE_KIND_ROCK] = U32_ONE;
    FpsGameInput input = {0};
    input.aim_pressed_edge = true;
    TEST_CHECK_OK(context, fps_game_items_step_actions(game, &input, TEST_TACTICAL_STEP, NULL));
    TEST_CHECK_U32_EQ(context, game->build_walls.active_count, U32_ONE);
    TEST_CHECK_U32_EQ(context, game->throwables.inventory[FPS_THROWABLE_KIND_ROCK], U32_ZERO);
    input.aim_pressed_edge = false;
    input.aim_held = true;
    TEST_CHECK_OK(context, fps_game_items_step_actions(game, &input, TEST_TACTICAL_STEP, NULL));
    TEST_CHECK_U32_EQ(context, game->build_walls.active_count, U32_ONE);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_game_item_actions_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_TACTICAL_ACTIONS_CASE, test_behavior}};
    const TestSuiteDesc suite = {TEST_FPS_GAME_ITEM_ACTIONS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
