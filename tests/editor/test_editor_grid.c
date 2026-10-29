#include "editor/test_editor_grid.h"
#include <string.h>
#include "core/engine_result.h"
#include "editor/editor_defs.h"
#include "editor/editor_grid.h"
#include "editor/test_editor_grid_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"

static void test_editor_grid_init_and_modes(TestCaseContext *ctx)
{
    EditorGrid grid;

    TEST_CHECK_OK(ctx, editor_grid_init(&grid, EDITOR_MODE_2D));
    TEST_CHECK_TRUE(ctx, grid.mode == EDITOR_MODE_2D);
    TEST_CHECK_FLOAT_NEAR(ctx, grid.cell_size, EDITOR_GRID_DEFAULT_CELL_2D, TEST_GRID_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_grid_set_mode(&grid, EDITOR_MODE_3D));
    TEST_CHECK_TRUE(ctx, grid.mode == EDITOR_MODE_3D);
    TEST_CHECK_FLOAT_NEAR(ctx, grid.cell_size, EDITOR_GRID_DEFAULT_CELL_3D, TEST_GRID_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_grid_set_cell_size(&grid, TEST_GRID_CUSTOM_CELL));
    TEST_CHECK_FLOAT_NEAR(ctx, grid.cell_size, TEST_GRID_CUSTOM_CELL, TEST_GRID_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_grid_set_extent(&grid, TEST_GRID_CUSTOM_EXTENT));
    TEST_CHECK_FLOAT_NEAR(ctx, grid.extent, TEST_GRID_CUSTOM_EXTENT, TEST_GRID_TOLERANCE);
}

static void test_editor_grid_snap_calculation(TestCaseContext *ctx)
{
    EditorGrid grid;

    TEST_CHECK_OK(ctx, editor_grid_init(&grid, EDITOR_MODE_3D));

    Vec3 raw_pos = vec3_create(TEST_GRID_RAW_X, TEST_GRID_RAW_Y, TEST_GRID_RAW_Z);
    Vec3 snapped_pos = vec3_zero();

    TEST_CHECK_OK(ctx, editor_grid_snap_position(&grid, raw_pos, &snapped_pos));
    TEST_CHECK_FLOAT_NEAR(ctx, snapped_pos.x, TEST_GRID_RAW_X, TEST_GRID_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_grid_set_snap(&grid, true, TEST_GRID_STEP));
    TEST_CHECK_OK(ctx, editor_grid_snap_position(&grid, raw_pos, &snapped_pos));
    TEST_CHECK_FLOAT_NEAR(ctx, snapped_pos.x, TEST_GRID_EXPECTED_X_ROUND, TEST_GRID_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, snapped_pos.y, TEST_GRID_EXPECTED_Y_ROUND, TEST_GRID_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, snapped_pos.z, TEST_GRID_EXPECTED_Z_ROUND, TEST_GRID_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_grid_set_mode(&grid, EDITOR_MODE_2D));
    TEST_CHECK_OK(ctx, editor_grid_snap_position(&grid, raw_pos, &snapped_pos));
    TEST_CHECK_FLOAT_NEAR(ctx, snapped_pos.z, EDITOR_F32_ZERO, TEST_GRID_TOLERANCE);

    TEST_CHECK_OK(ctx, editor_grid_set_snap(&grid, true, TEST_GRID_STEP_FIVE));
    TEST_CHECK_OK(ctx, editor_grid_snap_position(&grid, raw_pos, &snapped_pos));
    TEST_CHECK_FLOAT_NEAR(ctx, snapped_pos.x, TEST_GRID_EXPECTED_X_ROUND, TEST_GRID_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, snapped_pos.y, TEST_GRID_EXPECTED_Y_FIVE, TEST_GRID_TOLERANCE);
}

static void test_editor_grid_line_counts(TestCaseContext *ctx)
{
    EditorGrid grid;

    TEST_CHECK_OK(ctx, editor_grid_init(&grid, EDITOR_MODE_3D));
    uint32_t count = EDITOR_U32_ZERO;

    TEST_CHECK_OK(ctx, editor_grid_get_line_count(&grid, &count));
    uint32_t expected = ((EDITOR_GRID_DEFAULT_DIVISIONS * EDITOR_U32_TWO) + EDITOR_U32_ONE) * EDITOR_U32_TWO;
    TEST_CHECK_U32_EQ(ctx, count, expected);
}

static void test_editor_grid_invalid_arguments(TestCaseContext *ctx)
{
    EditorGrid grid;
    Vec3 pos = vec3_zero();
    uint32_t count = EDITOR_U32_ZERO;

    TEST_CHECK_RESULT(ctx, editor_grid_init(NULL, EDITOR_MODE_2D), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_grid_set_mode(NULL, EDITOR_MODE_2D), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_grid_set_cell_size(NULL, TEST_GRID_CUSTOM_CELL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_grid_set_cell_size(&grid, -TEST_GRID_CUSTOM_CELL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_grid_set_extent(NULL, TEST_GRID_CUSTOM_EXTENT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_grid_set_extent(&grid, -TEST_GRID_CUSTOM_EXTENT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_grid_set_snap(NULL, true, TEST_GRID_STEP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_grid_set_snap(&grid, true, -TEST_GRID_STEP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_grid_snap_position(NULL, pos, &pos), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_grid_snap_position(&grid, pos, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_grid_get_line_count(NULL, &count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_grid_get_line_count(&grid, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_editor_grid_cases[] = {
    {TEST_CASE_EDITOR_GRID_INIT, test_editor_grid_init_and_modes},
    {TEST_CASE_EDITOR_GRID_SNAP, test_editor_grid_snap_calculation},
    {TEST_CASE_EDITOR_GRID_LINES, test_editor_grid_line_counts},
    {TEST_CASE_EDITOR_GRID_INVALID, test_editor_grid_invalid_arguments}
};

void test_editor_grid_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)EDITOR_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_EDITOR_GRID_SUITE_NAME;
    suite.cases = k_editor_grid_cases;
    suite.case_count = sizeof(k_editor_grid_cases) / sizeof(k_editor_grid_cases[EDITOR_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
