#include "game/test_fps_gpu_material.h"
#include "core/core_defs.h"
#include "game/test_fps_gpu_material_defs.h"
#include "game/fps_gpu_material.h"
#include "framework/test_assertions.h"

static void test_material(TestCaseContext *context)
{
    FpsGpuView view = {0};
    Vec4 tint = fps_gpu_material_tint(&view, FPS_GPU_WHITE_PIXEL);
    TEST_CHECK_FLOAT_NEAR(context, tint.x, FPS_F32_ONE, MATH_EPSILON_F32);
    for (uint32_t mode = U32_ZERO; mode < FPS_BINOCULARS_MODE_COUNT; mode += U32_ONE) {
        view.thermal_surface = (Vec4){FPS_F32_ONE, (float)mode, TEST_GPU_MATERIAL_HEAT, FPS_F32_ZERO};
        tint = fps_gpu_material_tint(&view, FPS_GPU_WHITE_PIXEL);
        TEST_CHECK_FLOAT_NEAR(context, tint.x, TEST_GPU_MATERIAL_HEAT, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(context, tint.y, (float)mode, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(context, tint.z, FPS_F32_ONE, MATH_EPSILON_F32);
    }
    TEST_CHECK_RESULT(context, fps_gpu_draw_mesh(NULL, U32_ZERO, mat4_identity(), FPS_GPU_WHITE_PIXEL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gpu_draw_mesh(&view, FPS_GPU_MESH_COUNT, mat4_identity(), FPS_GPU_WHITE_PIXEL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gpu_material_draw_skinned(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_gpu_material_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_GPU_MATERIAL_CASE, test_material}};
    static const TestSuiteDesc suite = {TEST_GPU_MATERIAL_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
