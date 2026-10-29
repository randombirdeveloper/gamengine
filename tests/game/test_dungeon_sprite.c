#include "game/test_dungeon_sprite.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_sprite.h"
#include "game/test_dungeon_sprite_defs.h"

static void test_sprite_compute_frames(TestCaseContext *ctx)
{
    uint32_t idle = dungeon_sprite_compute_frame(TEST_SPRITE_ANIM_TIME_IDLE, false, false);
    TEST_CHECK_U32_EQ(ctx, idle, DUNGEON_SPRITE_FRAME_IDLE);

    uint32_t attack = dungeon_sprite_compute_frame(TEST_SPRITE_ANIM_TIME_IDLE, false, true);
    TEST_CHECK_U32_EQ(ctx, attack, DUNGEON_SPRITE_FRAME_ATTACK);

    uint32_t attack_moving = dungeon_sprite_compute_frame(TEST_SPRITE_ANIM_TIME_WALK, true, true);
    TEST_CHECK_U32_EQ(ctx, attack_moving, DUNGEON_SPRITE_FRAME_ATTACK);

    uint32_t walk1 = dungeon_sprite_compute_frame(TEST_SPRITE_ANIM_TIME_IDLE, true, false);
    TEST_CHECK_TRUE(ctx, walk1 == DUNGEON_SPRITE_FRAME_WALK_1 || walk1 == DUNGEON_SPRITE_FRAME_WALK_2);

    uint32_t walk2 = dungeon_sprite_compute_frame(TEST_SPRITE_ANIM_TIME_WALK, true, false);
    TEST_CHECK_TRUE(ctx, walk2 == DUNGEON_SPRITE_FRAME_WALK_1 || walk2 == DUNGEON_SPRITE_FRAME_WALK_2);
}

static void test_sprite_draw_all_types(TestCaseContext *ctx)
{
    uint32_t buffer[TEST_SPRITE_FB_WIDTH * TEST_SPRITE_FB_HEIGHT];

    for (uint32_t t = U32_ZERO; t < DUNGEON_SPRITE_TYPE_COUNT; t += U32_ONE) {
        memset(buffer, (int)U32_ZERO, sizeof(buffer));
        dungeon_sprite_draw(
            buffer,
            TEST_SPRITE_FB_WIDTH,
            TEST_SPRITE_FB_HEIGHT,
            t,
            TEST_SPRITE_CENTER_X,
            TEST_SPRITE_CENTER_Y,
            DUNGEON_SPRITE_FRAME_IDLE,
            false,
            DUNGEON_PAL_TRANSPARENT);

        bool has_pixels = false;
        size_t total = (size_t)TEST_SPRITE_FB_WIDTH * (size_t)TEST_SPRITE_FB_HEIGHT;
        for (size_t i = SIZE_ZERO; i < total; i += SIZE_ONE) {
            if (buffer[i] != U32_ZERO) {
                has_pixels = true;
                break;
            }
        }
        TEST_CHECK_TRUE(ctx, has_pixels);
    }
}

static void test_sprite_bounds_guards(TestCaseContext *ctx)
{
    uint32_t buffer[TEST_SPRITE_FB_WIDTH * TEST_SPRITE_FB_HEIGHT];
    memset(buffer, (int)U32_ZERO, sizeof(buffer));

    dungeon_sprite_draw(NULL, TEST_SPRITE_FB_WIDTH, TEST_SPRITE_FB_HEIGHT, DUNGEON_SPRITE_TYPE_KNIGHT, TEST_SPRITE_CENTER_X, TEST_SPRITE_CENTER_Y, DUNGEON_SPRITE_FRAME_IDLE, false, DUNGEON_PAL_TRANSPARENT);
    dungeon_sprite_draw(buffer, U32_ZERO, TEST_SPRITE_FB_HEIGHT, DUNGEON_SPRITE_TYPE_KNIGHT, TEST_SPRITE_CENTER_X, TEST_SPRITE_CENTER_Y, DUNGEON_SPRITE_FRAME_IDLE, false, DUNGEON_PAL_TRANSPARENT);
    dungeon_sprite_draw(buffer, TEST_SPRITE_FB_WIDTH, U32_ZERO, DUNGEON_SPRITE_TYPE_KNIGHT, TEST_SPRITE_CENTER_X, TEST_SPRITE_CENTER_Y, DUNGEON_SPRITE_FRAME_IDLE, false, DUNGEON_PAL_TRANSPARENT);
    dungeon_sprite_draw(buffer, TEST_SPRITE_FB_WIDTH, TEST_SPRITE_FB_HEIGHT, DUNGEON_SPRITE_TYPE_KNIGHT, TEST_SPRITE_OFFSCREEN_X, TEST_SPRITE_OFFSCREEN_Y, DUNGEON_SPRITE_FRAME_IDLE, false, DUNGEON_PAL_TRANSPARENT);

    TEST_CHECK_TRUE(ctx, true);
}

static const TestCaseDesc SPRITE_TEST_CASES[] = {
    { TEST_SPRITE_CASE_COMPUTE, test_sprite_compute_frames },
    { TEST_SPRITE_CASE_DRAW, test_sprite_draw_all_types },
    { TEST_SPRITE_CASE_BOUNDS, test_sprite_bounds_guards }
};

void test_dungeon_sprite_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SPRITE_SUITE_NAME;
    suite.cases = SPRITE_TEST_CASES;
    suite.case_count = sizeof(SPRITE_TEST_CASES) / sizeof(SPRITE_TEST_CASES[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
