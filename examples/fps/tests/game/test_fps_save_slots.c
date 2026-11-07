#include "game/test_fps_save_slots.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "fixtures/fixture_fps_game.h"
#include "game/fps_save_slots.h"
#include "game/fps_ceiling_light.h"
#include "game/test_fps_save_slots_defs.h"
#include "vfs/vfs_backend_mock.h"

static void init_vfs_mock(TestCaseContext *ctx, VfsContext *vfs, VfsBackendMock **out_mock)
{
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, out_mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(vfs, string_view_from_cstr("user"), I32_ZERO, vfs_backend_mock_as_backend(*out_mock), true));
}

static void test_query_and_empty(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    init_vfs_mock(ctx, &vfs, &mock);

    FpsSaveSlotMeta slots[FPS_SAVE_SLOT_COUNT] = {0};
    TEST_CHECK_OK(ctx, fps_save_slots_query_all(&vfs, ctx->allocator, slots));
    for (uint32_t i = U32_ZERO; i < FPS_SAVE_SLOT_COUNT; ++i) {
        TEST_CHECK_FALSE(ctx, slots[i].is_occupied);
        TEST_CHECK_U32_EQ(ctx, slots[i].slot_index, i);
    }
    TEST_CHECK_FALSE(ctx, fps_save_slots_has_any(&vfs, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, fps_save_slots_latest_index(&vfs, ctx->allocator), FPS_SAVE_SLOT_INVALID);

    TEST_CHECK_RESULT(ctx, fps_save_slots_query(NULL, ctx->allocator, U32_ZERO, &slots[U32_ZERO]), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_save_slots_query(&vfs, NULL, U32_ZERO, &slots[U32_ZERO]), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_save_slots_query(&vfs, ctx->allocator, FPS_SAVE_SLOT_COUNT, &slots[U32_ZERO]), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_save_slots_write(NULL, ctx->allocator, U32_ZERO, NULL, U32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_save_slots_read(NULL, ctx->allocator, U32_ZERO, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_save_slots_delete(NULL, U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_save_load_roundtrip(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    init_vfs_mock(ctx, &vfs, &mock);

    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    game->player.health = TEST_FPS_SAVE_TEST_HP;
    game->score = TEST_FPS_SAVE_TEST_SCORE;
    game->weapons.active_slot = FPS_WEAPON_GLOCK;
    game->hospital.doors[U32_ZERO].is_open = true;
    TEST_CHECK_OK(ctx, fps_ceiling_light_break(&game->room_lights, U32_ZERO));

    TEST_CHECK_OK(ctx, fps_save_slots_write(&vfs, ctx->allocator, FPS_SAVE_SLOT_0, game, TEST_FPS_SAVE_TEST_TIME, TEST_FPS_SAVE_LOCATION));
    TEST_CHECK_TRUE(ctx, fps_save_slots_has_any(&vfs, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, fps_save_slots_latest_index(&vfs, ctx->allocator), FPS_SAVE_SLOT_0);

    FpsSaveSlotMeta meta = {0};
    TEST_CHECK_OK(ctx, fps_save_slots_query(&vfs, ctx->allocator, FPS_SAVE_SLOT_0, &meta));
    TEST_CHECK_TRUE(ctx, meta.is_occupied);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)meta.player_hp, TEST_FPS_SAVE_TEST_HP);
    TEST_CHECK_U32_EQ(ctx, meta.score, TEST_FPS_SAVE_TEST_SCORE);

    FpsGame *restored = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &restored));
    uint32_t loaded_time = U32_ZERO;
    TEST_CHECK_OK(ctx, fps_save_slots_read(&vfs, ctx->allocator, FPS_SAVE_SLOT_0, restored, &loaded_time));
    TEST_CHECK_U32_EQ(ctx, restored->player.health, TEST_FPS_SAVE_TEST_HP);
    TEST_CHECK_U32_EQ(ctx, restored->score, TEST_FPS_SAVE_TEST_SCORE);
    TEST_CHECK_U32_EQ(ctx, restored->weapons.active_slot, FPS_WEAPON_GLOCK);
    TEST_CHECK_TRUE(ctx, restored->hospital.doors[U32_ZERO].is_open);
    TEST_CHECK_TRUE(ctx, restored->room_lights.is_broken[U32_ZERO]);
    TEST_CHECK_OK(ctx, fps_room_light_toggle(&restored->room_lights, U32_ZERO, NULL));
    TEST_CHECK_FALSE(ctx, fps_room_light_is_lit(&restored->room_lights, U32_ZERO));
    TEST_CHECK_FLOAT_NEAR(ctx, fps_room_light_get_ambient(&restored->room_lights, U32_ZERO), FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_U32_EQ(ctx, loaded_time, TEST_FPS_SAVE_TEST_TIME);

    TEST_CHECK_OK(ctx, fps_save_slots_delete(&vfs, FPS_SAVE_SLOT_0));
    TEST_CHECK_FALSE(ctx, fps_save_slots_has_any(&vfs, ctx->allocator));

    TEST_CHECK_OK(ctx, fps_game_destroy(restored));
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_corruption_and_backup_recovery(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    init_vfs_mock(ctx, &vfs, &mock);

    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    game->player.health = TEST_FPS_SAVE_TEST_HP;

    TEST_CHECK_OK(ctx, fps_save_slots_write(&vfs, ctx->allocator, FPS_SAVE_SLOT_1, game, TEST_FPS_SAVE_TEST_TIME, TEST_FPS_SAVE_LOCATION));

    uint8_t corrupt[16] = {0xDE, 0xAD, 0xBE, 0xEF};
    ByteSpan corrupt_span = {corrupt, sizeof(corrupt)};
    TEST_CHECK_OK(ctx, vfs_context_write_atomic(&vfs, string_view_from_cstr(FPS_SAVE_URI_SLOT_1), corrupt_span));

    FpsGame *restored = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &restored));
    uint32_t loaded_time = U32_ZERO;
    TEST_CHECK_OK(ctx, fps_save_slots_read(&vfs, ctx->allocator, FPS_SAVE_SLOT_1, restored, &loaded_time));
    TEST_CHECK_U32_EQ(ctx, restored->player.health, TEST_FPS_SAVE_TEST_HP);

    TEST_CHECK_OK(ctx, fps_game_destroy(restored));
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

void test_fps_save_slots_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_SAVE_SLOTS_CASE_QUERY, test_query_and_empty},
        {TEST_FPS_SAVE_SLOTS_CASE_ROUNDTRIP, test_save_load_roundtrip},
        {TEST_FPS_SAVE_SLOTS_CASE_CORRUPTION, test_corruption_and_backup_recovery}
    };
    TestSuiteDesc suite = {TEST_FPS_SAVE_SLOTS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
