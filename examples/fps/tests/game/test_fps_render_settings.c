#include "game/test_fps_render_settings.h"
#include "framework/test_assertions.h"
#include "game/fps_render_settings.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_render_settings_defs.h"
#include "game/test_fps_gpu_fixture_defs.h"
#include "game/fps_render_settings_defs.h"

static void test_settings(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsRenderSettings settings = {0};
    TEST_CHECK_OK(context, fps_render_settings_load(context->allocator, &fixture.vfs, &settings));
    TEST_CHECK_TRUE(context, settings.far_plane > settings.near_plane);
    TEST_CHECK_TRUE(context, settings.thermal_heat.x < settings.thermal_heat.z);
    TEST_CHECK_TRUE(context, settings.thermal_heat.z < settings.thermal_heat.y);
    for (uint32_t index = U32_ZERO; index < FPS_WEAPON_COUNT; index += U32_ONE) {
        TEST_CHECK_TRUE(context, settings.weapons[index].scale > FPS_F32_ZERO);
    }
    TEST_CHECK_RESULT(context, fps_render_settings_load(NULL, &fixture.vfs, &settings), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_render_settings_load(context->allocator, NULL, &settings), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_render_settings_load(context->allocator, &fixture.vfs, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    static const char *const invalid_heat[] = TEST_RENDER_HEAT_INVALID_VALUES;
    for (size_t index = INDEX_FIRST; index < sizeof(invalid_heat) / sizeof(invalid_heat[INDEX_FIRST]); index += INDEX_STEP) {
        StringView heat = string_view_from_cstr(invalid_heat[index]);
        TEST_CHECK_OK(context, vfs_context_write_atomic(&fixture.vfs, string_view_from_cstr(FPS_RENDER_SETTINGS_URI),
            (ByteSpan){(const uint8_t *)heat.bytes, heat.length_bytes}));
        TEST_CHECK_RESULT(context, fps_render_settings_load(context->allocator, &fixture.vfs, &settings), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    }
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_render_settings_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_RENDER_SETTINGS_CASE, test_settings}};
    TestSuiteDesc suite = {TEST_FPS_RENDER_SETTINGS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
