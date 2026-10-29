#include "game/test_dungeon_shake.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_shake.h"
#include "game/test_dungeon_shake_defs.h"

static void test_shake_init_and_trauma(TestCaseContext *ctx)
{
    DungeonShake shake;
    TEST_CHECK_OK(ctx, dungeon_shake_init(&shake));
    TEST_CHECK_FLOAT_NEAR(ctx, shake.trauma, DUNGEON_SHAKE_TRAUMA_MIN, TEST_SHAKE_EPSILON);

    float off_x = TEST_SHAKE_INIT_OFF;
    float off_y = TEST_SHAKE_INIT_OFF;
    TEST_CHECK_OK(ctx, dungeon_shake_get_offset(&shake, &off_x, &off_y));
    TEST_CHECK_FLOAT_NEAR(ctx, off_x, DUNGEON_SHAKE_TRAUMA_MIN, TEST_SHAKE_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, off_y, DUNGEON_SHAKE_TRAUMA_MIN, TEST_SHAKE_EPSILON);

    TEST_CHECK_OK(ctx, dungeon_shake_add_trauma(&shake, DUNGEON_SHAKE_TRAUMA_LIGHT));
    TEST_CHECK_FLOAT_NEAR(ctx, shake.trauma, DUNGEON_SHAKE_TRAUMA_LIGHT, TEST_SHAKE_EPSILON);

    TEST_CHECK_OK(ctx, dungeon_shake_add_trauma(&shake, TEST_SHAKE_ADD_OVERFLOW));
    TEST_CHECK_FLOAT_NEAR(ctx, shake.trauma, DUNGEON_SHAKE_TRAUMA_MAX, TEST_SHAKE_EPSILON);
}

static void test_shake_decay_and_offsets(TestCaseContext *ctx)
{
    DungeonShake shake;
    TEST_CHECK_OK(ctx, dungeon_shake_init(&shake));
    TEST_CHECK_OK(ctx, dungeon_shake_add_trauma(&shake, DUNGEON_SHAKE_TRAUMA_MEDIUM));

    TEST_CHECK_OK(ctx, dungeon_shake_update(&shake, TEST_SHAKE_DELTA_SEC));
    TEST_CHECK_TRUE(ctx, shake.trauma < DUNGEON_SHAKE_TRAUMA_MEDIUM);

    float off_x = TEST_SHAKE_DELTA_ZERO;
    float off_y = TEST_SHAKE_DELTA_ZERO;
    TEST_CHECK_OK(ctx, dungeon_shake_get_offset(&shake, &off_x, &off_y));

    TEST_CHECK_OK(ctx, dungeon_shake_update(&shake, TEST_SHAKE_LARGE_DELTA_SEC));
    TEST_CHECK_FLOAT_NEAR(ctx, shake.trauma, DUNGEON_SHAKE_TRAUMA_MIN, TEST_SHAKE_EPSILON);

    TEST_CHECK_OK(ctx, dungeon_shake_get_offset(&shake, &off_x, &off_y));
    TEST_CHECK_FLOAT_NEAR(ctx, off_x, DUNGEON_SHAKE_TRAUMA_MIN, TEST_SHAKE_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, off_y, DUNGEON_SHAKE_TRAUMA_MIN, TEST_SHAKE_EPSILON);
}

static void test_shake_invalid_args(TestCaseContext *ctx)
{
    float off_x = TEST_SHAKE_DELTA_ZERO;
    float off_y = TEST_SHAKE_DELTA_ZERO;
    TEST_CHECK_RESULT(ctx, dungeon_shake_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_shake_add_trauma(NULL, DUNGEON_SHAKE_TRAUMA_LIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_shake_update(NULL, TEST_SHAKE_DELTA_SEC), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_shake_get_offset(NULL, &off_x, &off_y), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    DungeonShake shake;
    TEST_CHECK_OK(ctx, dungeon_shake_init(&shake));
    TEST_CHECK_RESULT(ctx, dungeon_shake_get_offset(&shake, NULL, &off_y), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_shake_get_offset(&shake, &off_x, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_shake_cases[] = {
    {TEST_CASE_DUNGEON_SHAKE_INIT_TRAUMA, test_shake_init_and_trauma},
    {TEST_CASE_DUNGEON_SHAKE_DECAY_OFFSETS, test_shake_decay_and_offsets},
    {TEST_CASE_DUNGEON_SHAKE_INVALID_ARGS, test_shake_invalid_args}};

void test_dungeon_shake_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_SHAKE_SUITE_NAME;
    suite.cases = k_dungeon_shake_cases;
    suite.case_count = sizeof(k_dungeon_shake_cases) / sizeof(k_dungeon_shake_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
