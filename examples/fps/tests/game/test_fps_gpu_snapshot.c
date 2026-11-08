#include "game/test_fps_gpu_snapshot.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "debug/test_frame_snapshot_defs.h"
#include "game/fps_gpu_snapshot.h"
#include "game/test_fps_tactical_defs.h"
#include "game/fps_gpu_snapshot_defs.h"
#include "game/fps_game_module_types.h"
#include "game/fps_ui_renderer.h"
#include "game/fps_gpu_view_types.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_gpu_fixture_defs.h"
#include "game/test_fps_gpu_snapshot_defs.h"
#include "vfs/vfs_backend_mock.h"
#include "memory/failing_allocator.h"

static void test_snapshot(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    FpsGpuView *view = NULL;
    FpsGame *source = NULL;
    FpsRenderSnapshot snapshot = {0};
    FpsRenderSnapshot *game = &snapshot;
    VfsBackendMock *backend = NULL;
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    TEST_CHECK_OK(context, vfs_backend_mock_create(context->allocator, false, &backend));
    TEST_CHECK_OK(context, vfs_context_mount(&fixture.vfs, string_view_from_cstr(TEST_FRAME_SNAPSHOT_SCHEME), I32_ZERO,
        vfs_backend_mock_as_backend(backend), true));
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &source));
    TEST_CHECK_OK(context, fps_render_snapshot_capture(source, game));
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    StringView uri = string_view_from_cstr(TEST_FRAME_SNAPSHOT_URI);
    TEST_CHECK_OK(context, fps_gpu_snapshot_save(view, game, &fixture.vfs, uri, TEST_GPU_FIXTURE_DIMENSION, TEST_GPU_FIXTURE_DIMENSION));
    VfsEntryStat stat = {0};
    TEST_CHECK_OK(context, vfs_context_stat(&fixture.vfs, uri, &stat));
    PlatformWindow window = CORE_ZERO_INIT;
    window.config.width = TEST_GPU_FIXTURE_DIMENSION;
    window.config.height = TEST_GPU_FIXTURE_DIMENSION;
    FpsGameModule module = CORE_ZERO_INIT;
    module.allocator = context->allocator;
    module.game = source;
    module.gpu_view = view;
    module.window = &window;
    module.vfs = &fixture.vfs;
    FpsMenuScreen prior_screen = view->ui_renderer->menu.active_screen;
    TEST_CHECK_OK(context, fps_game_module_save_snapshot(&module, uri, FPS_GPU_SNAPSHOT_SHOP_VARIANT));
    TEST_CHECK_U32_EQ(context, (uint32_t)view->ui_renderer->menu.active_screen, (uint32_t)prior_screen);
    TEST_CHECK_OK(context, fps_game_module_save_snapshot(&module, uri, FPS_GPU_SNAPSHOT_LAMP_LIT));
    TEST_CHECK_OK(context, fps_game_module_save_snapshot(&module, uri, FPS_GPU_SNAPSHOT_LAMP_BROKEN));
    TEST_CHECK_TRUE(context, module.render_snapshot.room_lights.is_broken[U32_ZERO]);
    TEST_CHECK_FALSE(context, source->room_lights.is_broken[U32_ZERO]);
    source->build_walls.placement_distance = TEST_TACTICAL_DISTANCE;
    source->build_walls.fragment_seconds = TEST_TACTICAL_LIFETIME;
    source->build_walls.fragment_speed = TEST_TACTICAL_SPEED;
    source->build_walls.gravity = TEST_TACTICAL_GRAVITY;
    source->build_walls.crack_gap = TEST_TACTICAL_GAP;
    TEST_CHECK_OK(context, fps_game_module_save_snapshot(&module, uri, FPS_GPU_SNAPSHOT_BUILD_PREVIEW));
    TEST_CHECK_TRUE(context, module.render_snapshot.is_carrying_cube);
    TEST_CHECK_OK(context, fps_game_module_save_snapshot(&module, uri, FPS_GPU_SNAPSHOT_BUILD_DAMAGED));
    TEST_CHECK_U32_EQ(context, module.render_snapshot.build_walls.active_count, U32_ONE);
    TEST_CHECK_OK(context, fps_game_module_save_snapshot(&module, uri, FPS_GPU_SNAPSHOT_BUILD_COLLAPSE));
    TEST_CHECK_U32_EQ(context, module.render_snapshot.build_walls.active_count, U32_ZERO);
    TEST_CHECK_TRUE(context, module.render_snapshot.build_walls.walls[U32_ZERO].collapse_seconds > FPS_F32_ZERO);
    TEST_CHECK_U32_EQ(context, source->build_walls.active_count, U32_ZERO);
    TEST_CHECK_RESULT(context, fps_game_module_save_snapshot(&module, uri, FPS_GPU_SNAPSHOT_LAST_VARIANT + U32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    uint32_t resource_count = mock_rhi_device_get_total_active_resources(&fixture.backend);
    fixture.backend.fail_texture_alloc = true;
    TEST_CHECK_RESULT(context, fps_gpu_snapshot_save(view, game, &fixture.vfs, uri,
        TEST_GPU_FIXTURE_DIMENSION, TEST_GPU_FIXTURE_DIMENSION), ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE);
    fixture.backend.fail_texture_alloc = false;
    fixture.backend.fail_submit = true;
    TEST_CHECK_RESULT(context, fps_gpu_snapshot_save(view, game, &fixture.vfs, uri,
        TEST_GPU_FIXTURE_DIMENSION, TEST_GPU_FIXTURE_DIMENSION), ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE);
    fixture.backend.fail_submit = false;
    FailingAllocator failing = {0};
    Allocator *allocator = NULL;
    TEST_CHECK_OK(context, failing_allocator_init(&failing, context->allocator, U64_ONE, false, &allocator));
    view->allocator = allocator;
    TEST_CHECK_RESULT(context, fps_gpu_snapshot_save(view, game, &fixture.vfs, uri,
        TEST_GPU_FIXTURE_DIMENSION, TEST_GPU_FIXTURE_DIMENSION), ENGINE_RESULT_ERR_OUT_OF_MEMORY);
    view->allocator = context->allocator;
    TEST_CHECK_U32_EQ(context, mock_rhi_device_get_total_active_resources(&fixture.backend), resource_count);
    TEST_CHECK_RESULT(context, fps_gpu_snapshot_save(NULL, game, &fixture.vfs, uri,
        TEST_GPU_FIXTURE_DIMENSION, TEST_GPU_FIXTURE_DIMENSION), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    fixture.backend.is_frame_active = true;
    TEST_CHECK_RESULT(context, fps_gpu_snapshot_save(view, game, &fixture.vfs, uri,
        TEST_GPU_FIXTURE_DIMENSION, TEST_GPU_FIXTURE_DIMENSION), ENGINE_RESULT_ERR_CORRUPT_STATE);
    fixture.backend.is_frame_active = false;
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    TEST_CHECK_OK(context, fps_game_destroy(source));
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_gpu_snapshot_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_GPU_SNAPSHOT_CASE, test_snapshot}};
    TestSuiteDesc suite = {TEST_FPS_GPU_SNAPSHOT_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
