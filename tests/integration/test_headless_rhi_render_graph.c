#include "integration/test_headless_rhi_render_graph.h"
#include <stddef.h>
#include <string.h>
#include "assets/asset_manifest.h"
#include "assets/asset_registry.h"
#include "assets/loader_shader.h"
#include "core/core_defs.h"
#include "core/hash_fnv1a.h"
#include "core/string_view.h"
#include "framework/test_assertions.h"
#include "integration/test_headless_rhi_render_graph_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/core/camera_system.h"
#include "renderer/core/material_cache.h"
#include "renderer/core/render_graph.h"
#include "renderer/core/render_queue.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_context.h"

typedef struct IntegrationPassState {
    RhiBufferHandle vertex_buf;
    RhiBufferHandle index_buf;
    RhiTextureHandle color_target;
    RhiPipelineHandle pipeline;
    uint32_t prepared_items;
    uint32_t drawn_items;
} IntegrationPassState;

static EngineResult integration_pass_prepare(void *self, RenderGraphContext *ctx)
{
    IntegrationPassState *state = (IntegrationPassState *)self;
    state->prepared_items = TEST_RHI_RG_COUNT_ZERO;

    AABB3 in_box = {
        vec3_create(-TEST_RHI_RG_BOX_EXTENT, -TEST_RHI_RG_BOX_EXTENT, TEST_RHI_RG_IN_FRUSTUM_Z - TEST_RHI_RG_BOX_EXTENT),
        vec3_create(TEST_RHI_RG_BOX_EXTENT, TEST_RHI_RG_BOX_EXTENT, TEST_RHI_RG_IN_FRUSTUM_Z + TEST_RHI_RG_BOX_EXTENT)
    };
    AABB3 out_box = {
        vec3_create(-TEST_RHI_RG_BOX_EXTENT, -TEST_RHI_RG_BOX_EXTENT, TEST_RHI_RG_OUT_FRUSTUM_Z - TEST_RHI_RG_BOX_EXTENT),
        vec3_create(TEST_RHI_RG_BOX_EXTENT, TEST_RHI_RG_BOX_EXTENT, TEST_RHI_RG_OUT_FRUSTUM_Z + TEST_RHI_RG_BOX_EXTENT)
    };

    if (frustum_contains_aabb(&ctx->camera->frustum, in_box)) {
        RenderDrawCommand cmd_op = {
            .sort_key = render_key_build((uint8_t)TEST_RHI_RG_COUNT_ONE, (uint8_t)RENDER_TRANSLUCENCY_OPAQUE, (uint16_t)TEST_RHI_RG_COUNT_ONE, TEST_RHI_RG_COUNT_ONE, (uint16_t)TEST_RHI_RG_COUNT_ZERO),
            .vertex_buffer = state->vertex_buf,
            .index_buffer = state->index_buf,
            .index_count = TEST_RHI_RG_DRAW_INDEX_COUNT
        };
        EngineResult push_res = render_queue_push(ctx->queue, &cmd_op);
        if (engine_result_is_error(push_res)) {
            return push_res;
        }
        state->prepared_items += TEST_RHI_RG_COUNT_ONE;
    }

    if (frustum_contains_aabb(&ctx->camera->frustum, out_box)) {
        RenderDrawCommand cmd_dropped = {0};
        engine_result_ignore(render_queue_push(ctx->queue, &cmd_dropped));
        state->prepared_items += TEST_RHI_RG_COUNT_ONE;
    }

    if (frustum_contains_aabb(&ctx->camera->frustum, in_box)) {
        RenderDrawCommand cmd_tr = {
            .sort_key = render_key_build((uint8_t)TEST_RHI_RG_COUNT_ONE, (uint8_t)RENDER_TRANSLUCENCY_TRANSLUCENT, (uint16_t)TEST_RHI_RG_COUNT_ONE, TEST_RHI_RG_COUNT_ONE, (uint16_t)TEST_RHI_RG_COUNT_ZERO),
            .vertex_buffer = state->vertex_buf,
            .index_buffer = state->index_buf,
            .index_count = TEST_RHI_RG_DRAW_INDEX_COUNT
        };
        EngineResult push_res = render_queue_push(ctx->queue, &cmd_tr);
        if (engine_result_is_error(push_res)) {
            return push_res;
        }
        state->prepared_items += TEST_RHI_RG_COUNT_ONE;
    }

    return ENGINE_RESULT_OK;
}

static EngineResult integration_pass_execute(void *self, RenderGraphContext *ctx)
{
    IntegrationPassState *state = (IntegrationPassState *)self;
    state->drawn_items = TEST_RHI_RG_COUNT_ZERO;

    RhiRenderPassDesc pass_desc = {
        .color_attachments = { { .texture = state->color_target, .load_op = RHI_LOAD_OP_CLEAR, .store_op = RHI_STORE_OP_STORE } },
        .color_attachment_count = TEST_RHI_RG_COUNT_ONE
    };

    EngineResult res = rhi_cmd_begin_render_pass(ctx->cmd_list, &pass_desc);
    if (engine_result_is_error(res)) {
        return res;
    }

    size_t count = render_queue_count(ctx->queue);
    for (size_t i = TEST_RHI_RG_COUNT_ZERO; i < count; ++i) {
        RenderDrawCommand cmd = {0};
        res = render_queue_get(ctx->queue, i, &cmd);
        if (engine_result_is_error(res)) {
            return res;
        }
        res = rhi_cmd_bind_pipeline(ctx->cmd_list, state->pipeline);
        if (engine_result_is_error(res)) {
            return res;
        }
        res = rhi_cmd_bind_vertex_buffer(ctx->cmd_list, TEST_RHI_RG_COUNT_ZERO, cmd.vertex_buffer, (size_t)TEST_RHI_RG_COUNT_ZERO);
        if (engine_result_is_error(res)) {
            return res;
        }
        res = rhi_cmd_bind_index_buffer(ctx->cmd_list, cmd.index_buffer, (size_t)TEST_RHI_RG_COUNT_ZERO, RHI_INDEX_16BIT);
        if (engine_result_is_error(res)) {
            return res;
        }
        res = rhi_cmd_draw_indexed(ctx->cmd_list, cmd.index_count, TEST_RHI_RG_DRAW_INSTANCE_COUNT, TEST_RHI_RG_COUNT_ZERO, (int32_t)TEST_RHI_RG_COUNT_ZERO, TEST_RHI_RG_COUNT_ZERO);
        if (engine_result_is_error(res)) {
            return res;
        }
        state->drawn_items += TEST_RHI_RG_COUNT_ONE;
    }

    return rhi_cmd_end_render_pass(ctx->cmd_list);
}

static const RenderPassVTable INTEGRATION_PASS_VTABLE = {
    integration_pass_prepare,
    integration_pass_execute,
    NULL
};

static void test_headless_multi_frame_cull_sort_and_render(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, tracked));
    RhiDevice device = {0};
    mock_rhi_device_get_rhi_device(&mock_dev, &device);

    RhiBufferDesc vb_desc = { .size_bytes = sizeof(float) * 16U, .usage_flags = RHI_BUFFER_USAGE_VERTEX };
    RhiBufferHandle vb = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&device, &vb_desc, &vb));

    RhiBufferDesc ib_desc = { .size_bytes = sizeof(uint16_t) * 6U, .usage_flags = RHI_BUFFER_USAGE_INDEX };
    RhiBufferHandle ib = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&device, &ib_desc, &ib));

    RhiTextureDesc tex_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = (uint32_t)TEST_RHI_RG_VIEWPORT_W,
        .height = (uint32_t)TEST_RHI_RG_VIEWPORT_H,
        .layer_count = 1U,
        .mip_levels = 1U,
        .sample_count = 1U,
        .usage_flags = RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    RhiTextureHandle color_tex = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &tex_desc, &color_tex));

    RhiGraphicsPipelineDesc pipe_desc = { .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    RhiPipelineHandle pipe = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&device, &pipe_desc, &pipe));

    Transform3D cam_tf = transform3d_identity();
    cam_tf.position = vec3_create(0.0f, 0.0f, TEST_RHI_RG_CAM_Z);

    CameraComponent cam_comp = {0};
    TEST_CHECK_OK(ctx, camera_component_default_ortho(&cam_comp, TEST_RHI_RG_ORTHO_SIZE, TEST_RHI_RG_VIEWPORT_W / TEST_RHI_RG_VIEWPORT_H));
    cam_comp.near_clip = TEST_RHI_RG_NEAR;
    cam_comp.far_clip = TEST_RHI_RG_FAR;

    CameraFrameUniforms cam_uniforms = {0};
    TEST_CHECK_OK(ctx, camera_system_build_frame_uniforms(&cam_tf, &cam_comp, TEST_RHI_RG_VIEWPORT_W, TEST_RHI_RG_VIEWPORT_H, &cam_uniforms));

    RenderQueue queue = {0};
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_RHI_RG_QUEUE_CAP));
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_RHI_RG_CMD_CAP));
    RenderGraph graph = {0};
    TEST_CHECK_OK(ctx, render_graph_init(&graph, tracked));

    IntegrationPassState pass_state = { .vertex_buf = vb, .index_buf = ib, .color_target = color_tex, .pipeline = pipe };
    TEST_CHECK_OK(ctx, render_graph_add_pass(&graph, TEST_RHI_RG_PASS_NAME, &INTEGRATION_PASS_VTABLE, &pass_state));

    RenderGraphContext graph_ctx = { .device = &device, .cmd_list = &cmd_list, .camera = &cam_uniforms, .queue = &queue };

    for (uint32_t frame = TEST_RHI_RG_COUNT_ZERO; frame < TEST_RHI_RG_FRAME_COUNT; ++frame) {
        TEST_CHECK_OK(ctx, render_queue_clear(&queue));
        rhi_cmd_list_reset(&cmd_list);
        TEST_CHECK_OK(ctx, render_graph_execute(&graph, &graph_ctx));

        TEST_CHECK_U32_EQ(ctx, pass_state.prepared_items, TEST_RHI_RG_COUNT_TWO);
        TEST_CHECK_U32_EQ(ctx, pass_state.drawn_items, TEST_RHI_RG_COUNT_TWO);
        TEST_CHECK_U64_EQ(ctx, (uint64_t)render_queue_count(&queue), (uint64_t)TEST_RHI_RG_COUNT_TWO);

        RenderDrawCommand d0 = {0};
        RenderDrawCommand d1 = {0};
        TEST_CHECK_OK(ctx, render_queue_get(&queue, TEST_RHI_RG_COUNT_ZERO, &d0));
        TEST_CHECK_OK(ctx, render_queue_get(&queue, TEST_RHI_RG_COUNT_ONE, &d1));
        TEST_CHECK_TRUE(ctx, d0.sort_key <= d1.sort_key);

        TEST_CHECK_OK(ctx, rhi_device_submit_command_list(&device, &cmd_list));
        TEST_CHECK_OK(ctx, rhi_device_wait_idle(&device));
    }

    TEST_CHECK_OK(ctx, rhi_device_destroy_buffer(&device, vb));
    TEST_CHECK_OK(ctx, rhi_device_destroy_buffer(&device, ib));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));

    TEST_CHECK_OK(ctx, render_graph_cleanup(&graph));
    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));

    TEST_CHECK_U32_EQ(ctx, mock_rhi_device_get_total_active_resources(&mock_dev), TEST_RHI_RG_COUNT_ZERO);
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_headless_shader_hot_reload_and_zero_leaks(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    VfsContext vfs;
    TEST_CHECK_OK(ctx, vfs_context_create(tracked, &vfs));
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(tracked, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr("shaders"), 0, vfs_backend_mock_as_backend(mock), true));

    uint8_t shader_bytes[SHADER_HEADER_SIZE + 16U];
    memset(shader_bytes, (int)TEST_RHI_RG_COUNT_ONE, sizeof(shader_bytes));
    uint32_t magic = SHADER_HEADER_MAGIC;
    uint32_t stage = SHADER_STAGE_VERTEX;
    uint32_t format = SHADER_FORMAT_SPIRV;
    memcpy(&shader_bytes[SHADER_OFFSET_MAGIC], &magic, sizeof(uint32_t));
    memcpy(&shader_bytes[SHADER_OFFSET_STAGE], &stage, sizeof(uint32_t));
    memcpy(&shader_bytes[SHADER_OFFSET_FORMAT], &format, sizeof(uint32_t));

    ByteSpan span = { shader_bytes, sizeof(shader_bytes) };
    TEST_CHECK_OK(ctx, vfs_backend_mock_put_file(mock, string_view_from_cstr("test_shader.shdr"), span, 1U));

    AssetManifest manifest;
    TEST_CHECK_OK(ctx, asset_manifest_create(tracked, 4U, &manifest));
    AssetManifestRecord rec = {
        .asset_id = hash_fnv1a64_string_view(string_view_from_cstr(TEST_RHI_RG_SHADER_NAME)),
        .asset_type = ASSET_TYPE_SHADER,
        .logical_name_length = strlen(TEST_RHI_RG_SHADER_NAME),
        .uri_length = strlen(TEST_RHI_RG_SHADER_URI)
    };
    asset_string_copy(rec.logical_name, sizeof(rec.logical_name), TEST_RHI_RG_SHADER_NAME, rec.logical_name_length);
    asset_string_copy(rec.uri, sizeof(rec.uri), TEST_RHI_RG_SHADER_URI, rec.uri_length);
    TEST_CHECK_OK(ctx, asset_manifest_add_record(&manifest, &rec));

    AssetRegistry registry;
    TEST_CHECK_OK(ctx, asset_registry_create(tracked, &vfs, &manifest, 4U, &registry));

    AssetLoaderVTable shader_loader = {0};
    TEST_CHECK_OK(ctx, loader_shader_create_vtable(&shader_loader));
    TEST_CHECK_OK(ctx, asset_registry_register_loader(&registry, &shader_loader));

    AssetHandle handle = ASSET_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, asset_registry_acquire_by_name(&registry, string_view_from_cstr(TEST_RHI_RG_SHADER_NAME), &handle));
    TEST_CHECK_TRUE(ctx, asset_handle_is_valid(handle));

    void *data = NULL;
    TEST_CHECK_OK(ctx, asset_registry_get_data(&registry, handle, &data));
    TEST_CHECK_NOT_NULL(ctx, data);

    AssetShader *shdr = (AssetShader *)data;
    TEST_CHECK_U32_EQ(ctx, shdr->stage, SHADER_STAGE_VERTEX);

    TEST_CHECK_OK(ctx, asset_registry_reload_by_id(&registry, rec.asset_id));
    TEST_CHECK_OK(ctx, asset_registry_release(&registry, handle));
    TEST_CHECK_OK(ctx, asset_registry_destroy(&registry));
    TEST_CHECK_OK(ctx, asset_manifest_destroy(&manifest));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc INTEGRATION_RHI_RG_CASES[] = {
    { TEST_INTEGRATION_CASE_MULTI_FRAME, test_headless_multi_frame_cull_sort_and_render },
    { TEST_INTEGRATION_CASE_SHADER_HOT_RELOAD, test_headless_shader_hot_reload_and_zero_leaks }
};

void test_headless_rhi_render_graph_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_INTEGRATION_RHI_RG_SUITE,
        .cases = INTEGRATION_RHI_RG_CASES,
        .case_count = sizeof(INTEGRATION_RHI_RG_CASES) / sizeof(INTEGRATION_RHI_RG_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
