#include "game/test_dungeon_particles.h"
#include <stddef.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_particles.h"
#include "game/test_dungeon_particles_defs.h"

static void test_particles_lifecycle_and_burst(TestCaseContext *ctx)
{
    DungeonParticlePool pool;
    TEST_CHECK_OK(ctx, dungeon_particles_init(&pool));
    TEST_CHECK_U32_EQ(ctx, dungeon_particles_get_alive_count(&pool), 0U);

    TEST_CHECK_OK(ctx, dungeon_particles_emit_burst(
        &pool,
        TEST_PARTICLES_CENTER_X,
        TEST_PARTICLES_CENTER_Y,
        TEST_PARTICLES_COUNT,
        DUNGEON_HEX_PARTICLE_BLOOD,
        DUNGEON_PARTICLE_SPEED_DEFAULT,
        DUNGEON_PARTICLE_LIFETIME_DEFAULT));

    TEST_CHECK_U32_EQ(ctx, dungeon_particles_get_alive_count(&pool), TEST_PARTICLES_COUNT);

    TEST_CHECK_OK(ctx, dungeon_particles_update(&pool, TEST_PARTICLES_STEP_SEC));
    TEST_CHECK_U32_EQ(ctx, dungeon_particles_get_alive_count(&pool), TEST_PARTICLES_COUNT);

    TEST_CHECK_OK(ctx, dungeon_particles_update(&pool, TEST_PARTICLES_EXPIRE_SEC));
    TEST_CHECK_U32_EQ(ctx, dungeon_particles_get_alive_count(&pool), 0U);
}

static void test_particles_render_and_wrapping(TestCaseContext *ctx)
{
    DungeonParticlePool pool;
    TEST_CHECK_OK(ctx, dungeon_particles_init(&pool));

    TEST_CHECK_OK(ctx, dungeon_particles_emit_burst(
        &pool,
        (float)(TEST_PARTICLES_BUF_W / 2U),
        (float)(TEST_PARTICLES_BUF_H / 2U),
        TEST_PARTICLES_COUNT,
        DUNGEON_HEX_PARTICLE_GOLD,
        DUNGEON_PARTICLE_SPEED_DEFAULT,
        DUNGEON_PARTICLE_LIFETIME_DEFAULT));

    uint32_t pixels[TEST_PARTICLES_BUF_SIZE] = {0};
    TEST_CHECK_OK(ctx, dungeon_particles_render(
        &pool,
        pixels,
        TEST_PARTICLES_BUF_W,
        TEST_PARTICLES_BUF_H,
        0.0f,
        0.0f));

    uint32_t colored_pixels = 0U;
    for (uint32_t i = 0U; i < TEST_PARTICLES_BUF_SIZE; ++i) {
        if (pixels[i] == DUNGEON_HEX_PARTICLE_GOLD) {
            colored_pixels += 1U;
        }
    }
    TEST_CHECK_TRUE(ctx, colored_pixels > 0U);

    TEST_CHECK_OK(ctx, dungeon_particles_emit_burst(
        &pool,
        0.0f,
        0.0f,
        TEST_PARTICLES_LARGE_COUNT,
        DUNGEON_HEX_PARTICLE_SPARK,
        0.0f,
        0.0f));
    TEST_CHECK_U32_EQ(ctx, dungeon_particles_get_alive_count(&pool), DUNGEON_MAX_PARTICLES);
}

static void test_particles_invalid_args(TestCaseContext *ctx)
{
    uint32_t pixels[16] = {0};
    TEST_CHECK_RESULT(ctx, dungeon_particles_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_particles_emit_burst(NULL, 0.0f, 0.0f, 4U, 0U, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_particles_update(NULL, 0.1f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_particles_render(NULL, pixels, 4U, 4U, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_U32_EQ(ctx, dungeon_particles_get_alive_count(NULL), 0U);

    DungeonParticlePool pool;
    TEST_CHECK_OK(ctx, dungeon_particles_init(&pool));
    TEST_CHECK_RESULT(ctx, dungeon_particles_emit_burst(&pool, 0.0f, 0.0f, 0U, 0U, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_particles_update(&pool, -1.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_particles_render(&pool, NULL, 4U, 4U, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_particles_render(&pool, pixels, 0U, 4U, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_particles_cases[] = {
    {TEST_CASE_DUNGEON_PARTICLES_BURST, test_particles_lifecycle_and_burst},
    {TEST_CASE_DUNGEON_PARTICLES_RENDER, test_particles_render_and_wrapping},
    {TEST_CASE_DUNGEON_PARTICLES_INVALID, test_particles_invalid_args}};

void test_dungeon_particles_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_PARTICLES_SUITE_NAME;
    suite.cases = k_dungeon_particles_cases;
    suite.case_count = sizeof(k_dungeon_particles_cases) / sizeof(k_dungeon_particles_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
