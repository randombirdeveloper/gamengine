#include "game/test_fps_gpu_view.h"
#include <stddef.h>
#include "assets/loader_skinned_mesh_defs.h"
#include "game/test_fps_skeletal_assets_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_gpu_view.h"
#include "game/fps_gpu_view_types.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_gpu_fixture_defs.h"
#include "game/fps_viewmodel_anim_defs.h"

static EngineResult gpu_view_oom(Allocator *allocator, void *user_data)
{
    (void)user_data;
    TestFpsGpuFixture fixture = {0};
    EngineResult status = test_fps_gpu_fixture_init(&fixture, allocator);
    if (status != ENGINE_RESULT_OK) { return status; }
    FpsGpuView *view = NULL;
    status = fps_gpu_view_create(allocator, &fixture.device, &fixture.vfs, &view);
    if (view != NULL) { engine_result_ignore(fps_gpu_view_destroy(view)); }
    test_fps_gpu_fixture_cleanup(&fixture);
    return status;
}

static void test_gpu_render(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGpuView *view = NULL;
    FpsGame *source = NULL;
    FpsRenderSnapshot snapshot = {0};
    FpsRenderSnapshot *game = &snapshot;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &source));
    TEST_CHECK_OK(context, fps_render_snapshot_capture(source, game));
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    TEST_CHECK_OK(context, fps_gpu_view_render(view, game));
    TEST_CHECK_TRUE(context, fixture.backend.recorder.stats.draw_indexed_count > U32_ZERO);
    game->weapons.vm_anim.state = FPS_VM_ANIM_STATE_FIRE;
    game->weapons.vm_anim.anim_time = FPS_F32_HALF;
    game->weapons.vm_anim.duration = FPS_F32_ONE;
    TEST_CHECK_OK(context, fps_gpu_view_render(view, game));
    TEST_CHECK_TRUE(context, view->has_arms_skinned);
    bool animated = false;
    for (uint32_t joint = U32_ZERO; joint < view->arms_joint_count; joint += U32_ONE) {
        Mat4 identity = mat4_identity();
        for (uint32_t element = U32_ZERO; element < FPS_TEST_PALETTE_ELEMENTS; element += U32_ONE) {
            if (view->arms_palette[joint].m[element] != identity.m[element]) { animated = true; }
        }
    }
    TEST_CHECK_TRUE(context, animated);
    fixture.backend.simulate_minimized = true;
    TEST_CHECK_OK(context, fps_gpu_view_render(view, game));
    fixture.backend.simulate_minimized = false;
    TEST_CHECK_OK(context, fps_gpu_view_render(view, game));
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    TEST_CHECK_OK(context, fps_game_destroy(source));
    test_fps_gpu_fixture_cleanup(&fixture);
}

static void test_gpu_oom(TestCaseContext *context)
{
    FpsGpuView *view = NULL;
    TEST_CHECK_RESULT(context, fps_gpu_view_create(context->allocator, NULL, NULL, &view), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gpu_view_render(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_gpu_view_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    fixture_memory_run_oom_sweep(context, gpu_view_oom, NULL, TEST_GPU_FIXTURE_OOM_LIMIT);
}

static void test_skin_guard(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    uint8_t *bytes = NULL;
    size_t size = SIZE_ZERO;
    StringView uri = string_view_from_cstr(TEST_FPS_SKELETAL_ARMS_SMESH);
    TEST_CHECK_OK(context, vfs_context_read_entire_file(&fixture.vfs, uri, context->allocator, &bytes, &size));
    bytes[LOADER_SKINNED_MESH_HEADER_SIZE + offsetof(SkinnedVertex, joint_indices)] = (uint8_t)SKINNED_MESH_MAX_JOINTS;
    TEST_CHECK_OK(context, vfs_context_write_atomic(&fixture.vfs, uri, byte_span_from_parts(bytes, size)));
    TEST_CHECK_OK(context, allocator_free(context->allocator, bytes, size));
    FpsGpuView *view = NULL;
    TEST_CHECK_RESULT(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_TRUE(context, view == NULL);
    test_fps_gpu_fixture_cleanup(&fixture);
}
void test_fps_gpu_view_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_GPU_VIEW_CASE, test_gpu_render}, {TEST_GPU_VIEW_OOM, test_gpu_oom},
        {TEST_GPU_VIEW_SKIN_GUARD, test_skin_guard}};
    TestSuiteDesc suite = {TEST_GPU_VIEW_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
