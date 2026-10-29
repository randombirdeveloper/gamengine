#include "renderer/passes_2d/test_sprite_batch_pass.h"
#include <stddef.h>
#include <string.h>
#include "framework/test_assertions.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/core/camera_system.h"
#include "renderer/passes_2d/sprite_batch_pass.h"
#include "renderer/passes_2d/test_sprite_batch_pass_defs.h"

static void test_setup_common_objects(
    TestCaseContext *ctx,
    Allocator *allocator,
    MockRhiDevice *mock_dev,
    RhiDevice *device,
    RhiPipelineHandle *pipe,
    RhiSamplerHandle *sampler,
    RhiTextureHandle *color_tex,
    CameraFrameUniforms *uniforms)
{
    TEST_CHECK_OK(ctx, mock_rhi_device_init(mock_dev, allocator));
    mock_rhi_device_get_rhi_device(mock_dev, device);

    RhiGraphicsPipelineDesc pipe_desc = { .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(device, &pipe_desc, pipe));

    RhiSamplerDesc samp_desc = {
        .min_filter = RHI_FILTER_MODE_NEAREST,
        .mag_filter = RHI_FILTER_MODE_NEAREST,
        .mipmap_mode = RHI_FILTER_MODE_NEAREST,
        .address_u = RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE,
        .address_v = RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE,
        .address_w = RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE,
        .max_anisotropy = SPRITE_FLOAT_ONE
    };
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(device, &samp_desc, sampler));

    RhiTextureDesc tex_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = (uint32_t)TEST_BATCH_VIEWPORT_W, .height = (uint32_t)TEST_BATCH_VIEWPORT_H,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U, .usage_flags = RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(device, &tex_desc, color_tex));

    Transform3D cam_tf = transform3d_identity();
    cam_tf.position = vec3_create(SPRITE_FLOAT_ZERO, SPRITE_FLOAT_ZERO, TEST_BATCH_CAM_Z);
    CameraComponent cam_comp = {0};
    TEST_CHECK_OK(ctx, camera_component_default_ortho(&cam_comp, TEST_BATCH_ORTHO_SIZE, TEST_BATCH_VIEWPORT_W / TEST_BATCH_VIEWPORT_H));
    cam_comp.near_clip = TEST_BATCH_NEAR;
    cam_comp.far_clip = TEST_BATCH_FAR;
    TEST_CHECK_OK(ctx, camera_system_build_frame_uniforms(&cam_tf, &cam_comp, TEST_BATCH_VIEWPORT_W, TEST_BATCH_VIEWPORT_H, uniforms));
}

static void test_sprite_batch_coalesce_1000_sprites(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    RhiPipelineHandle pipe = {0};
    RhiSamplerHandle sampler = {0};
    RhiTextureHandle color_tex = {0};
    CameraFrameUniforms cam_uniforms = {0};
    test_setup_common_objects(ctx, tracked, &mock_dev, &device, &pipe, &sampler, &color_tex, &cam_uniforms);

    RhiTextureDesc atlas_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = (uint32_t)TEST_BATCH_VIEWPORT_W, .height = (uint32_t)TEST_BATCH_VIEWPORT_H,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U, .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    RhiTextureHandle atlas_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &atlas_desc, &atlas_tex));

    SpriteBatchPassDesc pass_desc = {
        .pipeline = pipe, .sampler = sampler, .color_target = color_tex, .max_sprites = TEST_BATCH_MAX_SPRITES
    };
    SpriteBatchPass pass = {0};
    TEST_CHECK_OK(ctx, sprite_batch_pass_init(&pass, tracked, &device, &pass_desc));

    Sprite2DComponent sprite = {0};
    TEST_CHECK_OK(ctx, sprite_component_init(&sprite));
    sprite.size = vec2_create(TEST_BATCH_SPRITE_SIZE, TEST_BATCH_SPRITE_SIZE);
    sprite.texture = atlas_tex;

    Transform3D tf = transform3d_identity();
    for (uint32_t i = TEST_BATCH_COUNT_ZERO; i < TEST_BATCH_COALESCE_COUNT; ++i) {
        float gx = (float)(i % TEST_BATCH_GRID_MOD) * TEST_BATCH_GRID_SCALE;
        float gy = (float)(i / TEST_BATCH_GRID_DIV) * TEST_BATCH_GRID_SCALE;
        tf.position = vec3_create(gx, gy, SPRITE_FLOAT_ZERO);
        TEST_CHECK_OK(ctx, sprite_batch_pass_submit(&pass, &sprite, &tf));
    }

    RenderQueue queue = {0};
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_BATCH_QUEUE_CAP));
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_BATCH_CMD_CAP));

    RenderGraphContext graph_ctx = { .device = &device, .cmd_list = &cmd_list, .camera = &cam_uniforms, .queue = &queue };
    TEST_CHECK_OK(ctx, sprite_batch_pass_prepare(&pass, &graph_ctx));
    TEST_CHECK_OK(ctx, sprite_batch_pass_execute(&pass, &graph_ctx));

    TEST_CHECK_OK(ctx, rhi_device_submit_command_list(&device, &cmd_list));
    TEST_CHECK_OK(ctx, rhi_device_wait_idle(&device));

    MockRhiRecorder *recorder = NULL;
    TEST_CHECK_OK(ctx, mock_rhi_device_get_recorder(&mock_dev, &recorder));
    TEST_CHECK_U32_EQ(ctx, recorder->stats.draw_indexed_count, TEST_BATCH_DRAW_CALL_ONE);
    TEST_CHECK_U32_EQ(ctx, sprite_batch_pass_get_draw_call_count(&pass), TEST_BATCH_DRAW_CALL_ONE);
    TEST_CHECK_U32_EQ(ctx, sprite_batch_pass_get_drawn_count(&pass), TEST_BATCH_COALESCE_COUNT);
    TEST_CHECK_U32_EQ(ctx, sprite_batch_pass_get_culled_count(&pass), TEST_BATCH_COUNT_ZERO);

    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, sprite_batch_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, atlas_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_sprite_batch_cull_and_multi_texture(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    RhiPipelineHandle pipe = {0};
    RhiSamplerHandle sampler = {0};
    RhiTextureHandle color_tex = {0};
    CameraFrameUniforms cam_uniforms = {0};
    test_setup_common_objects(ctx, tracked, &mock_dev, &device, &pipe, &sampler, &color_tex, &cam_uniforms);

    RhiTextureDesc tex_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = (uint32_t)TEST_BATCH_VIEWPORT_W, .height = (uint32_t)TEST_BATCH_VIEWPORT_H,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U, .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    RhiTextureHandle tex_a = {0};
    RhiTextureHandle tex_b = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &tex_desc, &tex_a));
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &tex_desc, &tex_b));

    SpriteBatchPassDesc pass_desc = {
        .pipeline = pipe, .sampler = sampler, .color_target = color_tex, .max_sprites = TEST_BATCH_MAX_SPRITES
    };
    SpriteBatchPass pass = {0};
    TEST_CHECK_OK(ctx, sprite_batch_pass_init(&pass, tracked, &device, &pass_desc));

    Sprite2DComponent sprite_a = {0};
    Sprite2DComponent sprite_b = {0};
    TEST_CHECK_OK(ctx, sprite_component_init(&sprite_a));
    TEST_CHECK_OK(ctx, sprite_component_init(&sprite_b));
    sprite_a.size = vec2_create(TEST_BATCH_SPRITE_SIZE, TEST_BATCH_SPRITE_SIZE);
    sprite_b.size = vec2_create(TEST_BATCH_SPRITE_SIZE, TEST_BATCH_SPRITE_SIZE);
    sprite_a.texture = tex_a;
    sprite_b.texture = tex_b;

    Transform3D in_tf = transform3d_identity();
    in_tf.position = vec3_create(TEST_BATCH_IN_BOUNDS_X, TEST_BATCH_IN_BOUNDS_X, SPRITE_FLOAT_ZERO);
    for (uint32_t i = TEST_BATCH_COUNT_ZERO; i < 5U; ++i) {
        TEST_CHECK_OK(ctx, sprite_batch_pass_submit(&pass, &sprite_a, &in_tf));
        TEST_CHECK_OK(ctx, sprite_batch_pass_submit(&pass, &sprite_b, &in_tf));
    }

    Transform3D out_tf = transform3d_identity();
    out_tf.position = vec3_create(TEST_BATCH_OUT_OF_BOUNDS_X, TEST_BATCH_OUT_OF_BOUNDS_X, SPRITE_FLOAT_ZERO);
    for (uint32_t i = TEST_BATCH_COUNT_ZERO; i < TEST_BATCH_OUT_FRUSTUM_COUNT; ++i) {
        TEST_CHECK_OK(ctx, sprite_batch_pass_submit(&pass, &sprite_a, &out_tf));
    }

    RenderQueue queue = {0};
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_BATCH_QUEUE_CAP));
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_BATCH_CMD_CAP));

    RenderGraphContext graph_ctx = { .device = &device, .cmd_list = &cmd_list, .camera = &cam_uniforms, .queue = &queue };
    TEST_CHECK_OK(ctx, sprite_batch_pass_prepare(&pass, &graph_ctx));
    TEST_CHECK_OK(ctx, sprite_batch_pass_execute(&pass, &graph_ctx));

    TEST_CHECK_OK(ctx, rhi_device_submit_command_list(&device, &cmd_list));
    TEST_CHECK_OK(ctx, rhi_device_wait_idle(&device));

    MockRhiRecorder *recorder = NULL;
    TEST_CHECK_OK(ctx, mock_rhi_device_get_recorder(&mock_dev, &recorder));
    TEST_CHECK_U32_EQ(ctx, recorder->stats.draw_indexed_count, TEST_BATCH_DRAW_CALL_TWO);
    TEST_CHECK_U32_EQ(ctx, sprite_batch_pass_get_draw_call_count(&pass), TEST_BATCH_DRAW_CALL_TWO);
    TEST_CHECK_U32_EQ(ctx, sprite_batch_pass_get_drawn_count(&pass), TEST_BATCH_IN_FRUSTUM_COUNT);
    TEST_CHECK_U32_EQ(ctx, sprite_batch_pass_get_culled_count(&pass), TEST_BATCH_OUT_FRUSTUM_COUNT);

    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, sprite_batch_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, tex_a));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, tex_b));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc SPRITE_BATCH_CASES[] = {
    { TEST_SPRITE_BATCH_CASE_COALESCE_1000, test_sprite_batch_coalesce_1000_sprites },
    { TEST_SPRITE_BATCH_CASE_CULL_AND_MULTI_TEX, test_sprite_batch_cull_and_multi_texture }
};

void test_sprite_batch_pass_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_SPRITE_BATCH_SUITE,
        .cases = SPRITE_BATCH_CASES,
        .case_count = sizeof(SPRITE_BATCH_CASES) / sizeof(SPRITE_BATCH_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
