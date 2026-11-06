#include "gameplay/test_game_save_manager.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "gameplay/game_save_manager.h"
#include "gameplay/test_game_save_manager_defs.h"
#include "vfs/vfs_backend_mock.h"

static void init_sample_save(GameSaveData *data)
{
    memset(data, 0, sizeof(GameSaveData));
    data->magic = GAME_SAVE_MAGIC;
    data->schema_version = GAME_SAVE_SCHEMA_VERSION;
    memcpy(data->game_version, "0.1.0", 5u);
    memcpy(data->module_version, "0.1.0", 5u);
    memcpy(data->scene_id, "hospital_main", 13u);
    memcpy(data->checkpoint_id, "cp_reception", 12u);
    data->playtime_seconds = TEST_GAME_SAVE_PLAYTIME;
    data->player_health = TEST_GAME_SAVE_HEALTH;
    data->player_max_health = TEST_GAME_SAVE_MAX_HEALTH;
    data->player_stamina = TEST_GAME_SAVE_STAMINA;
    data->ammo_primary = 30u;
    data->ammo_reserve_primary = 90u;
    data->grenade_count = 2u;
    data->keycards_bitmask = 1u;
    data->objective_bitmask = 3u;
}

static void test_save_load_roundtrip(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));

    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr("user"), 0u,
        vfs_backend_mock_as_backend(mock), true));

    GameSaveData save_data;
    init_sample_save(&save_data);

    TEST_CHECK_OK(ctx, game_save_manager_save_checkpoint(&vfs, ctx->allocator, &save_data));

    GameSaveData loaded_data;
    GameSaveLoadStatus status = GAME_SAVE_LOAD_NOT_FOUND;
    TEST_CHECK_OK(ctx, game_save_manager_load(&vfs, ctx->allocator, &loaded_data, &status));
    TEST_CHECK_I64_EQ(ctx, (int64_t)status, (int64_t)GAME_SAVE_LOAD_OK);
    TEST_CHECK_FLOAT_NEAR(ctx, loaded_data.player_health, TEST_GAME_SAVE_HEALTH, 0.001f);
    TEST_CHECK_U32_EQ(ctx, loaded_data.ammo_primary, 30u);
    TEST_CHECK_U32_EQ(ctx, loaded_data.grenade_count, 2u);
    TEST_CHECK_U32_EQ(ctx, loaded_data.keycards_bitmask, 1u);
    TEST_CHECK_TRUE(ctx, game_save_manager_verify_checksum(&loaded_data));

    engine_result_ignore(vfs_context_destroy(&vfs));
}

static void test_backup_fallback_on_corrupt(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));

    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr("user"), 0u,
        vfs_backend_mock_as_backend(mock), true));

    GameSaveData first_save;
    init_sample_save(&first_save);
    first_save.player_health = 50.0f;
    TEST_CHECK_OK(ctx, game_save_manager_save_checkpoint(&vfs, ctx->allocator, &first_save));

    GameSaveData second_save;
    init_sample_save(&second_save);
    second_save.player_health = 90.0f;
    TEST_CHECK_OK(ctx, game_save_manager_save_checkpoint(&vfs, ctx->allocator, &second_save));

    uint8_t garbage[sizeof(GameSaveData)];
    memset(garbage, 0xff, sizeof(garbage));
    ByteSpan corrupt_span = { .bytes = garbage, .length_bytes = sizeof(garbage) };
    TEST_CHECK_OK(ctx, vfs_context_write_atomic(&vfs, string_view_from_cstr(GAME_SAVE_PRIMARY_PATH), corrupt_span));

    GameSaveData fallback_data;
    GameSaveLoadStatus status = GAME_SAVE_LOAD_NOT_FOUND;
    TEST_CHECK_OK(ctx, game_save_manager_load(&vfs, ctx->allocator, &fallback_data, &status));
    TEST_CHECK_I64_EQ(ctx, (int64_t)status, (int64_t)GAME_SAVE_LOAD_FROM_BACKUP);
    TEST_CHECK_FLOAT_NEAR(ctx, fallback_data.player_health, 50.0f, 0.001f);
    TEST_CHECK_TRUE(ctx, game_save_manager_verify_checksum(&fallback_data));

    engine_result_ignore(vfs_context_destroy(&vfs));
}

static void test_save_null_guards(TestCaseContext *ctx)
{
    GameSaveData data;
    GameSaveLoadStatus status;
    TEST_CHECK_TRUE(ctx, engine_result_is_error(game_save_manager_compute_checksum(NULL)));
    TEST_CHECK_FALSE(ctx, game_save_manager_verify_checksum(NULL));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(game_save_manager_save_checkpoint(NULL, ctx->allocator, &data)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(game_save_manager_save_checkpoint(NULL, NULL, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(game_save_manager_load(NULL, ctx->allocator, &data, &status)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(game_save_manager_load(NULL, NULL, NULL, NULL)));
}

static const TestCaseDesc k_cases[] = {
    {TEST_GAME_SAVE_ROUNDTRIP, test_save_load_roundtrip},
    {TEST_GAME_SAVE_BACKUP_FALLBACK, test_backup_fallback_on_corrupt},
    {TEST_GAME_SAVE_NULL_GUARDS, test_save_null_guards}
};

void test_game_save_manager_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_GAME_SAVE_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[TEST_GAME_SAVE_FIRST_INDEX]);
    test_runner_register_suite(runner, &suite);
}
