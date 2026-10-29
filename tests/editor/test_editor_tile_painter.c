#include "editor/test_editor_tile_painter.h"
#include <string.h>
#include "core/core_defs.h"
#include "editor/editor_tile_painter.h"
#include "editor/test_editor_tile_painter_defs.h"
#include "framework/test_assertions.h"

static void test_tile_painter_init_and_modes(TestCaseContext *ctx)
{
    EditorTilePainter painter;
    EngineResult res = editor_tile_painter_init(&painter, TEST_GRID_W, TEST_GRID_H);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, painter.width == TEST_GRID_W);
    TEST_CHECK_TRUE(ctx, painter.height == TEST_GRID_H);
    TEST_CHECK_TRUE(ctx, painter.active_tile == TILE_TYPE_FLOOR);
    TEST_CHECK_TRUE(ctx, painter.active_tool == TILE_TOOL_BRUSH);

    res = editor_tile_painter_set_active_tile(&painter, TILE_TYPE_WALL);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, painter.active_tile == TILE_TYPE_WALL);

    res = editor_tile_painter_set_tool(&painter, TILE_TOOL_ERASE);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, painter.active_tool == TILE_TOOL_ERASE);

    res = editor_tile_painter_clear(&painter, TILE_TYPE_EMPTY);
    TEST_CHECK_OK(ctx, res);
}

static void test_tile_painter_brush_erase_fill(TestCaseContext *ctx)
{
    EditorTilePainter painter;
    TEST_CHECK_OK(ctx, editor_tile_painter_init(&painter, TEST_GRID_W, TEST_GRID_H));
    TEST_CHECK_OK(ctx, editor_tile_painter_clear(&painter, TILE_TYPE_EMPTY));

    TEST_CHECK_OK(ctx, editor_tile_painter_set_active_tile(&painter, TILE_TYPE_WALL));
    TEST_CHECK_OK(ctx, editor_tile_painter_set_tool(&painter, TILE_TOOL_BRUSH));

    TEST_CHECK_OK(ctx, editor_tile_painter_paint_at(&painter, TEST_PAINT_X, TEST_PAINT_Y));
    uint8_t tile = TILE_TYPE_EMPTY;
    TEST_CHECK_OK(ctx, editor_tile_painter_get_tile(&painter, TEST_PAINT_X, TEST_PAINT_Y, &tile));
    TEST_CHECK_TRUE(ctx, tile == TILE_TYPE_WALL);

    TEST_CHECK_OK(ctx, editor_tile_painter_set_tool(&painter, TILE_TOOL_ERASE));
    TEST_CHECK_OK(ctx, editor_tile_painter_paint_at(&painter, TEST_PAINT_X, TEST_PAINT_Y));
    TEST_CHECK_OK(ctx, editor_tile_painter_get_tile(&painter, TEST_PAINT_X, TEST_PAINT_Y, &tile));
    TEST_CHECK_TRUE(ctx, tile == TILE_TYPE_EMPTY);

    TEST_CHECK_OK(ctx, editor_tile_painter_set_active_tile(&painter, TILE_TYPE_WATER));
    TEST_CHECK_OK(ctx, editor_tile_painter_set_tool(&painter, TILE_TOOL_FILL));
    TEST_CHECK_OK(ctx, editor_tile_painter_paint_at(&painter, 0, 0));
    TEST_CHECK_OK(ctx, editor_tile_painter_get_tile(&painter, 0, 0, &tile));
    TEST_CHECK_TRUE(ctx, tile == TILE_TYPE_WATER);
    TEST_CHECK_OK(ctx, editor_tile_painter_get_tile(&painter, 1, 1, &tile));
    TEST_CHECK_TRUE(ctx, tile == TILE_TYPE_WATER);
}

static void test_tile_painter_world_coordinates(TestCaseContext *ctx)
{
    uint32_t gx = 0;
    uint32_t gy = 0;
    EngineResult res = editor_tile_painter_world_to_grid(TEST_WORLD_X, TEST_WORLD_Y, TEST_CELL_SIZE, &gx, &gy);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, gx == TEST_EXPECTED_GX);
    TEST_CHECK_TRUE(ctx, gy == TEST_EXPECTED_GY);
}

static void test_tile_painter_invalid_arguments(TestCaseContext *ctx)
{
    EditorTilePainter painter;
    TEST_CHECK_OK(ctx, editor_tile_painter_init(&painter, TEST_GRID_W, TEST_GRID_H));

    uint8_t tile = 0;
    uint32_t gx = 0;
    uint32_t gy = 0;

    TEST_CHECK_RESULT(ctx, editor_tile_painter_init(NULL, TEST_GRID_W, TEST_GRID_H), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_init(&painter, 0, TEST_GRID_H), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_init(&painter, TEST_GRID_W, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_set_active_tile(NULL, TILE_TYPE_WALL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_set_active_tile(&painter, TILE_TOTAL_TYPES), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_set_tool(NULL, TILE_TOOL_BRUSH), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_paint_at(NULL, 0, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_paint_at(&painter, TEST_GRID_W, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_get_tile(NULL, 0, 0, &tile), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_get_tile(&painter, 0, 0, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_clear(NULL, TILE_TYPE_EMPTY), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_clear(&painter, TILE_TOTAL_TYPES), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_world_to_grid(0.0f, 0.0f, 0.0f, &gx, &gy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_tile_painter_world_to_grid(0.0f, 0.0f, 32.0f, NULL, &gy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc TILE_TEST_CASES[] = {
    { TEST_CASE_TILE_INIT, test_tile_painter_init_and_modes },
    { TEST_CASE_TILE_PAINT, test_tile_painter_brush_erase_fill },
    { TEST_CASE_TILE_WORLD, test_tile_painter_world_coordinates },
    { TEST_CASE_TILE_INVALID, test_tile_painter_invalid_arguments }
};

void test_editor_tile_painter_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_TILE_PAINTER_SUITE_NAME;
    suite.cases = TILE_TEST_CASES;
    suite.case_count = sizeof(TILE_TEST_CASES) / sizeof(TILE_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
