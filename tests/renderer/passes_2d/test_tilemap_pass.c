#include "renderer/passes_2d/test_tilemap_pass.h"
#include <stddef.h>
#include <string.h>
#include "framework/test_assertions.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/core/camera_system.h"
#include "renderer/passes_2d/test_tilemap_pass_defs.h"
#include "renderer/passes_2d/tilemap_pass.h"

static void test_setup_common_tilemap_objects(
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
        .width = (uint32_t)TEST_TP_VIEWPORT_W, .height = (uint32_t)TEST_TP_VIEWPORT_H,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U, .usage_flags = RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(device, &tex_desc, color_tex));

    Transform3D cam_tf = transform3d_identity();
    cam_tf.position = vec3_create(SPRITE_FLOAT_ZERO, SPRITE_FLOAT_ZERO, TEST_TP_CAM_Z);
    CameraComponent cam_comp = {0};
    TEST_CHECK_OK(ctx, camera_component_default_ortho(&cam_comp, TEST_TP_ORTHO_SIZE, TEST_TP_VIEWPORT_W / TEST_TP_VIEWPORT_H));
    cam_comp.near_clip = TEST_TP_NEAR;
    cam_comp.far_clip = TEST_TP_FAR;
    TEST_CHECK_OK(ctx, camera_system_build_frame_uniforms(&cam_tf, &cam_comp, TEST_TP_VIEWPORT_W, TEST_TP_VIEWPORT_H, uniforms));
}

static void test_tilemap_pass_chunk_culling_and_draw(TestCaseContext *ctx)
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
    test_setup_common_tilemap_objects(ctx, tracked, &mock_dev, &device, &pipe, &sampler, &color_tex, &cam_uniforms);

    RhiTextureDesc tileset_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = (uint32_t)TEST_TP_VIEWPORT_W, .height = (uint32_t)TEST_TP_VIEWPORT_H,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U, .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    RhiTextureHandle tileset_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &tileset_desc, &tileset_tex));

    TilemapPassDesc pass_desc = {
        .pipeline = pipe, .sampler = sampler, .color_target = color_tex, .max_visible_chunks = TEST_TP_MAX_CHUNKS
    };
    TilemapPass pass = {0};
    TEST_CHECK_OK(ctx, tilemap_pass_init(&pass, tracked, &device, &pass_desc));

    TilemapComponent map = {0};
    TEST_CHECK_OK(ctx, tilemap_component_init(&map, tracked, TEST_TP_MAP_W, TEST_TP_MAP_H,
                                              TEST_TP_TILE_W, TEST_TP_TILE_H, TEST_TP_CHUNK_SIZE, TEST_TP_LAYERS));
    map.texture = tileset_tex;

    TEST_CHECK_OK(ctx, tilemap_component_set_tile(&map, 0U, 1U, 1U, TEST_TP_POPULATE_TILE_ID));
    TEST_CHECK_OK(ctx, tilemap_component_set_tile(&map, 0U, 20U, 20U, TEST_TP_POPULATE_TILE_ID));

    Transform3D tf = transform3d_identity();
    TEST_CHECK_OK(ctx, tilemap_pass_submit(&pass, &map, &tf));

    RenderQueue queue = {0};
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_TP_QUEUE_CAP));
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_TP_CMD_CAP));

    RenderGraphContext graph_ctx = { .device = &device, .cmd_list = &cmd_list, .camera = &cam_uniforms, .queue = &queue };
    TEST_CHECK_OK(ctx, tilemap_pass_prepare(&pass, &graph_ctx));
    TEST_CHECK_OK(ctx, tilemap_pass_execute(&pass, &graph_ctx));

    TEST_CHECK_OK(ctx, rhi_device_submit_command_list(&device, &cmd_list));
    TEST_CHECK_OK(ctx, rhi_device_wait_idle(&device));

    TEST_CHECK_TRUE(ctx, tilemap_pass_get_visible_chunks(&pass) > 0U);
    TEST_CHECK_TRUE(ctx, tilemap_pass_get_culled_chunks(&pass) > 0U);
    TEST_CHECK_U32_EQ(ctx, tilemap_pass_get_draw_call_count(&pass), TEST_TP_DRAW_CALL_ONE);

    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, tilemap_component_cleanup(&map));
    TEST_CHECK_OK(ctx, tilemap_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, tileset_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_tilemap_pass_dirty_chunk_rebuild(TestCaseContext *ctx)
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
    test_setup_common_tilemap_objects(ctx, tracked, &mock_dev, &device, &pipe, &sampler, &color_tex, &cam_uniforms);

    RhiTextureDesc tileset_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = (uint32_t)TEST_TP_VIEWPORT_W, .height = (uint32_t)TEST_TP_VIEWPORT_H,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U, .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    RhiTextureHandle tileset_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &tileset_desc, &tileset_tex));

    TilemapPassDesc pass_desc = {
        .pipeline = pipe, .sampler = sampler, .color_target = color_tex, .max_visible_chunks = TEST_TP_MAX_CHUNKS
    };
    TilemapPass pass = {0};
    TEST_CHECK_OK(ctx, tilemap_pass_init(&pass, tracked, &device, &pass_desc));

    TilemapComponent map = {0};
    TEST_CHECK_OK(ctx, tilemap_component_init(&map, tracked, TEST_TP_MAP_W, TEST_TP_MAP_H,
                                              TEST_TP_TILE_W, TEST_TP_TILE_H, TEST_TP_CHUNK_SIZE, TEST_TP_LAYERS));
    map.texture = tileset_tex;
    TEST_CHECK_OK(ctx, tilemap_component_set_tile(&map, 0U, 1U, 1U, TEST_TP_POPULATE_TILE_ID));

    Transform3D tf = transform3d_identity();
    TEST_CHECK_OK(ctx, tilemap_pass_submit(&pass, &map, &tf));

    RenderQueue queue = {0};
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_TP_QUEUE_CAP));
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_TP_CMD_CAP));

    RenderGraphContext graph_ctx = { .device = &device, .cmd_list = &cmd_list, .camera = &cam_uniforms, .queue = &queue };
    TEST_CHECK_OK(ctx, tilemap_pass_prepare(&pass, &graph_ctx));
    TEST_CHECK_OK(ctx, tilemap_pass_execute(&pass, &graph_ctx));
    uint32_t rebuild_f1 = tilemap_pass_get_rebuild_count(&pass);
    TEST_CHECK_TRUE(ctx, rebuild_f1 > 0U);

    TEST_CHECK_OK(ctx, render_queue_clear(&queue));
    rhi_cmd_list_reset(&cmd_list);
    TEST_CHECK_OK(ctx, tilemap_pass_prepare(&pass, &graph_ctx));
    TEST_CHECK_OK(ctx, tilemap_pass_execute(&pass, &graph_ctx));
    uint32_t rebuild_f2 = tilemap_pass_get_rebuild_count(&pass);
    TEST_CHECK_U32_EQ(ctx, rebuild_f2, rebuild_f1);

    TEST_CHECK_OK(ctx, tilemap_component_set_tile(&map, 0U, 2U, 2U, TEST_TP_MUTATE_TILE_ID));
    TEST_CHECK_OK(ctx, render_queue_clear(&queue));
    rhi_cmd_list_reset(&cmd_list);
    TEST_CHECK_OK(ctx, tilemap_pass_prepare(&pass, &graph_ctx));
    TEST_CHECK_OK(ctx, tilemap_pass_execute(&pass, &graph_ctx));
    uint32_t rebuild_f3 = tilemap_pass_get_rebuild_count(&pass);
    TEST_CHECK_TRUE(ctx, rebuild_f3 > rebuild_f2);

    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, tilemap_component_cleanup(&map));
    TEST_CHECK_OK(ctx, tilemap_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, tileset_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc TILEMAP_PASS_CASES[] = {
    { TEST_TILEMAP_PASS_CASE_CULL_AND_DRAW, test_tilemap_pass_chunk_culling_and_draw },
    { TEST_TILEMAP_PASS_CASE_DIRTY_REBUILD, test_tilemap_pass_dirty_chunk_rebuild }
};

void test_tilemap_pass_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_TILEMAP_PASS_SUITE,
        .cases = TILEMAP_PASS_CASES,
        .case_count = sizeof(TILEMAP_PASS_CASES) / sizeof(TILEMAP_PASS_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
