#include "game/test_fps_objective.h"
#include <string.h>
#include "game/fps_objective.h"
#include "game/test_fps_objective_defs.h"
#include "framework/test_assertions.h"

static void test_init_and_add(TestCaseContext *ctx)
{
    FpsObjectiveManager mgr;
    TEST_CHECK_OK(ctx, fps_objective_manager_init(&mgr, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, mgr.count, 0u);

    FpsObjectiveDesc d1 = {
        .objective_id = TEST_FPS_OBJ_ID_ENTRANCE,
        .section_id = 1u,
        .type = FPS_OBJECTIVE_TYPE_REACH_VOLUME,
        .target_hash = 0x1111ULL,
        .required_count = 1u
    };
    TEST_CHECK_OK(ctx, fps_objective_manager_add(&mgr, &d1, FPS_OBJECTIVE_STATUS_ACTIVE));
    TEST_CHECK_U32_EQ(ctx, mgr.count, 1u);
    TEST_CHECK_U32_EQ(ctx, fps_objective_manager_get_active_id(&mgr), TEST_FPS_OBJ_ID_ENTRANCE);

    FpsObjectiveDesc d2 = {
        .objective_id = TEST_FPS_OBJ_ID_RECEPTION,
        .section_id = 2u,
        .type = FPS_OBJECTIVE_TYPE_COLLECT_ITEM,
        .target_hash = TEST_FPS_OBJ_TARGET_KEYCARD,
        .required_count = TEST_FPS_OBJ_REQ_COUNT
    };
    TEST_CHECK_OK(ctx, fps_objective_manager_add(&mgr, &d2, FPS_OBJECTIVE_STATUS_LOCKED));
    TEST_CHECK_U32_EQ(ctx, mgr.count, 2u);

    TEST_CHECK_OK(ctx, fps_objective_manager_cleanup(&mgr));
}

static void test_progress_and_complete(TestCaseContext *ctx)
{
    FpsObjectiveManager mgr;
    TEST_CHECK_OK(ctx, fps_objective_manager_init(&mgr, ctx->allocator));

    FpsObjectiveDesc d1 = {
        .objective_id = TEST_FPS_OBJ_ID_ENTRANCE,
        .section_id = 1u,
        .type = FPS_OBJECTIVE_TYPE_REACH_VOLUME,
        .target_hash = 0x1111ULL,
        .required_count = 1u
    };
    FpsObjectiveDesc d2 = {
        .objective_id = TEST_FPS_OBJ_ID_RECEPTION,
        .section_id = 2u,
        .type = FPS_OBJECTIVE_TYPE_COLLECT_ITEM,
        .target_hash = TEST_FPS_OBJ_TARGET_KEYCARD,
        .required_count = TEST_FPS_OBJ_REQ_COUNT
    };
    TEST_CHECK_OK(ctx, fps_objective_manager_add(&mgr, &d1, FPS_OBJECTIVE_STATUS_ACTIVE));
    TEST_CHECK_OK(ctx, fps_objective_manager_add(&mgr, &d2, FPS_OBJECTIVE_STATUS_LOCKED));

    TEST_CHECK_FALSE(ctx, fps_objective_manager_is_all_completed(&mgr));

    TEST_CHECK_OK(ctx, fps_objective_manager_notify_event(&mgr, FPS_OBJECTIVE_TYPE_REACH_VOLUME, 0x1111ULL, 1u));

    FpsObjectiveState s1;
    TEST_CHECK_OK(ctx, fps_objective_manager_get_state(&mgr, TEST_FPS_OBJ_ID_ENTRANCE, &s1));
    TEST_CHECK_U32_EQ(ctx, s1.status, FPS_OBJECTIVE_STATUS_COMPLETED);

    TEST_CHECK_U32_EQ(ctx, fps_objective_manager_get_active_id(&mgr), TEST_FPS_OBJ_ID_RECEPTION);

    for (uint32_t i = 0u; i < TEST_FPS_OBJ_REQ_COUNT; i += 1u) {
        TEST_CHECK_OK(ctx, fps_objective_manager_notify_event(&mgr, FPS_OBJECTIVE_TYPE_COLLECT_ITEM, TEST_FPS_OBJ_TARGET_KEYCARD, 1u));
    }

    FpsObjectiveState s2;
    TEST_CHECK_OK(ctx, fps_objective_manager_get_state(&mgr, TEST_FPS_OBJ_ID_RECEPTION, &s2));
    TEST_CHECK_U32_EQ(ctx, s2.status, FPS_OBJECTIVE_STATUS_COMPLETED);
    TEST_CHECK_U32_EQ(ctx, s2.current_count, TEST_FPS_OBJ_REQ_COUNT);

    TEST_CHECK_TRUE(ctx, fps_objective_manager_is_all_completed(&mgr));

    TEST_CHECK_OK(ctx, fps_objective_manager_cleanup(&mgr));
}

static void test_status_override(TestCaseContext *ctx)
{
    FpsObjectiveManager mgr;
    TEST_CHECK_OK(ctx, fps_objective_manager_init(&mgr, ctx->allocator));

    FpsObjectiveDesc d1 = {
        .objective_id = TEST_FPS_OBJ_ID_ENTRANCE,
        .section_id = 1u,
        .type = FPS_OBJECTIVE_TYPE_REACH_VOLUME,
        .target_hash = 0x1111ULL,
        .required_count = 1u
    };
    TEST_CHECK_OK(ctx, fps_objective_manager_add(&mgr, &d1, FPS_OBJECTIVE_STATUS_LOCKED));

    TEST_CHECK_OK(ctx, fps_objective_manager_set_status(&mgr, TEST_FPS_OBJ_ID_ENTRANCE, FPS_OBJECTIVE_STATUS_ACTIVE));
    TEST_CHECK_U32_EQ(ctx, fps_objective_manager_get_active_id(&mgr), TEST_FPS_OBJ_ID_ENTRANCE);

    TEST_CHECK_OK(ctx, fps_objective_manager_set_status(&mgr, TEST_FPS_OBJ_ID_ENTRANCE, FPS_OBJECTIVE_STATUS_FAILED));

    FpsObjectiveState s1;
    TEST_CHECK_OK(ctx, fps_objective_manager_get_state(&mgr, TEST_FPS_OBJ_ID_ENTRANCE, &s1));
    TEST_CHECK_U32_EQ(ctx, s1.status, FPS_OBJECTIVE_STATUS_FAILED);

    TEST_CHECK_OK(ctx, fps_objective_manager_cleanup(&mgr));
}

static void test_obj_null_guards(TestCaseContext *ctx)
{
    FpsObjectiveManager mgr;
    FpsObjectiveDesc d = {0};
    FpsObjectiveState s = {0};

    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_objective_manager_init(NULL, ctx->allocator)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_objective_manager_init(&mgr, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_objective_manager_cleanup(NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_objective_manager_add(NULL, &d, 0u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_objective_manager_add(&mgr, NULL, 0u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_objective_manager_notify_event(NULL, 0u, 0u, 0u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_objective_manager_get_state(NULL, 1u, &s)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_objective_manager_get_state(&mgr, 1u, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_objective_manager_set_status(NULL, 1u, 0u)));
    TEST_CHECK_FALSE(ctx, fps_objective_manager_is_all_completed(NULL));
    TEST_CHECK_U32_EQ(ctx, fps_objective_manager_get_active_id(NULL), 0u);
}

static const TestCaseDesc k_cases[] = {
    {TEST_FPS_OBJ_INIT_AND_ADD, test_init_and_add},
    {TEST_FPS_OBJ_PROGRESS_AND_COMPLETE, test_progress_and_complete},
    {TEST_FPS_OBJ_STATUS_OVERRIDE, test_status_override},
    {TEST_FPS_OBJ_NULL_GUARDS, test_obj_null_guards}
};

void test_fps_objective_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_OBJECTIVE_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[TEST_FPS_OBJ_FIRST_INDEX]);
    test_runner_register_suite(runner, &suite);
}
