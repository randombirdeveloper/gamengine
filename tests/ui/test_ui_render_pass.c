#include "ui/test_ui_render_pass.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "ui/test_ui_render_pass_defs.h"
#include "ui/ui_layout.h"
#include "ui/ui_render_pass.h"

static void test_setup_common_ui_objects(
    TestCaseContext *ctx,
    Allocator *allocator,
    MockRhiDevice *mock_dev,
    RhiDevice *device,
    RhiPipelineHandle *pipe,
    RhiSamplerHandle *sampler,
    RhiTextureHandle *color_tex)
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
        .max_anisotropy = UI_FLOAT_ONE
    };
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(device, &samp_desc, sampler));

    RhiTextureDesc tex_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = (uint32_t)TEST_UIP_VIEWPORT_W, .height = (uint32_t)TEST_UIP_VIEWPORT_H,
        .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U, .usage_flags = RHI_TEXTURE_USAGE_COLOR_TARGET
    };
    TEST_CHECK_OK(ctx, rhi_device_create_texture(device, &tex_desc, color_tex));
}

static void test_ui_render_pass_panel_draw(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    RhiPipelineHandle pipe = {0};
    RhiSamplerHandle sampler = {0};
    RhiTextureHandle color_tex = {0};
    test_setup_common_ui_objects(ctx, tracked, &mock_dev, &device, &pipe, &sampler, &color_tex);

    UiCanvasPassDesc pass_desc = {
        .pipeline = pipe, .sampler = sampler, .color_target = color_tex, .max_quads = TEST_UIP_MAX_QUADS
    };
    UiCanvasPass pass = {0};
    TEST_CHECK_OK(ctx, ui_canvas_pass_init(&pass, tracked, &device, &pass_desc));

    UiWidgetTree tree = {0};
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, tracked, NULL));

    UiTransform root_tf = {0};
    TEST_CHECK_OK(ctx, ui_layout_transform_default(&root_tf));
    root_tf.rect = (UiRect){ 10.0f, 10.0f, 200.0f, 100.0f };
    uint32_t root_idx = 0U;
    Vec4 col = vec4_create(1.0f, 1.0f, 1.0f, 1.0f);
    TEST_CHECK_OK(ctx, ui_widget_tree_create_panel(&tree, UI_WIDGET_INVALID_INDEX, &root_tf, col, &root_idx));

    TEST_CHECK_OK(ctx, ui_widget_tree_update_layout(&tree, TEST_UIP_VIEWPORT_W, TEST_UIP_VIEWPORT_H));
    TEST_CHECK_OK(ctx, ui_canvas_pass_submit(&pass, &tree, TEST_UIP_VIEWPORT_W, TEST_UIP_VIEWPORT_H));

    RenderQueue queue = {0};
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_UIP_QUEUE_CAP));
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_UIP_CMD_CAP));

    RenderGraphContext graph_ctx = { .device = &device, .cmd_list = &cmd_list, .queue = &queue };
    TEST_CHECK_OK(ctx, ui_canvas_pass_prepare(&pass, &graph_ctx));
    TEST_CHECK_OK(ctx, ui_canvas_pass_execute(&pass, &graph_ctx));

    TEST_CHECK_U32_EQ(ctx, ui_canvas_pass_get_draw_call_count(&pass), 1U);
    TEST_CHECK_U32_EQ(ctx, ui_canvas_pass_get_quad_count(&pass), 1U);

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
    TEST_CHECK_OK(ctx, ui_canvas_pass_cleanup(&pass));

    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_ui_render_pass_submit_and_clear(TestCaseContext *ctx)
{
    UiCanvasPass pass = {0};
    UiWidgetTree tree = {0};

    TEST_CHECK_RESULT(ctx, ui_canvas_pass_submit(NULL, &tree, TEST_UIP_VIEWPORT_W, TEST_UIP_VIEWPORT_H),
                      ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ui_canvas_pass_submit(&pass, NULL, TEST_UIP_VIEWPORT_W, TEST_UIP_VIEWPORT_H),
                      ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ui_canvas_pass_clear(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    pass.active_tree = &tree;
    TEST_CHECK_OK(ctx, ui_canvas_pass_clear(&pass));
    TEST_CHECK_NULL(ctx, pass.active_tree);
}

static void test_ui_render_pass_batch_split(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    RhiPipelineHandle pipe = {0};
    RhiSamplerHandle sampler = {0};
    RhiTextureHandle color_tex = {0};
    test_setup_common_ui_objects(ctx, tracked, &mock_dev, &device, &pipe, &sampler, &color_tex);

    RhiTextureDesc td = {
        .dimension = RHI_TEXTURE_DIMENSION_2D, .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = 64U, .height = 64U, .layer_count = 1U, .mip_levels = 1U, .sample_count = 1U,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    RhiTextureHandle tex_a = {0}, tex_b = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &td, &tex_a));
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&device, &td, &tex_b));

    UiCanvasPassDesc pass_desc = {
        .pipeline = pipe, .sampler = sampler, .color_target = color_tex, .max_quads = TEST_UIP_MAX_QUADS
    };
    UiCanvasPass pass = {0};
    TEST_CHECK_OK(ctx, ui_canvas_pass_init(&pass, tracked, &device, &pass_desc));

    UiWidgetTree tree = {0};
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, tracked, NULL));

    UiTransform tf = {0};
    TEST_CHECK_OK(ctx, ui_layout_transform_default(&tf));
    tf.rect = (UiRect){ 0.0f, 0.0f, 50.0f, 50.0f };
    Vec4 col = vec4_create(1.0f, 1.0f, 1.0f, 1.0f);
    uint32_t i0 = 0U, i1 = 0U, i2 = 0U, i3 = 0U;
    TEST_CHECK_OK(ctx, ui_widget_tree_create_panel(&tree, UI_WIDGET_INVALID_INDEX, &tf, col, &i0));
    TEST_CHECK_OK(ctx, ui_widget_tree_create_panel(&tree, UI_WIDGET_INVALID_INDEX, &tf, col, &i1));
    TEST_CHECK_OK(ctx, ui_widget_tree_create_panel(&tree, UI_WIDGET_INVALID_INDEX, &tf, col, &i2));
    TEST_CHECK_OK(ctx, ui_widget_tree_create_panel(&tree, UI_WIDGET_INVALID_INDEX, &tf, col, &i3));
    tree.widgets[i0].texture = tex_a;
    tree.widgets[i1].texture = tex_a;
    tree.widgets[i2].texture = tex_b;
    tree.widgets[i3].texture = tex_b;

    TEST_CHECK_OK(ctx, ui_widget_tree_update_layout(&tree, TEST_UIP_VIEWPORT_W, TEST_UIP_VIEWPORT_H));
    TEST_CHECK_OK(ctx, ui_canvas_pass_submit(&pass, &tree, TEST_UIP_VIEWPORT_W, TEST_UIP_VIEWPORT_H));

    RenderQueue queue = {0};
    TEST_CHECK_OK(ctx, render_queue_init(&queue, tracked, TEST_UIP_QUEUE_CAP));
    RhiCmdList cmd_list = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, tracked, TEST_UIP_CMD_CAP));

    RenderGraphContext graph_ctx = { .device = &device, .cmd_list = &cmd_list, .queue = &queue };
    TEST_CHECK_OK(ctx, ui_canvas_pass_prepare(&pass, &graph_ctx));
    TEST_CHECK_OK(ctx, ui_canvas_pass_execute(&pass, &graph_ctx));

    TEST_CHECK_U32_EQ(ctx, ui_canvas_pass_get_draw_call_count(&pass), 2U);
    TEST_CHECK_U32_EQ(ctx, ui_canvas_pass_get_quad_count(&pass), 4U);

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, render_queue_cleanup(&queue));
    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
    TEST_CHECK_OK(ctx, ui_canvas_pass_cleanup(&pass));

    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, tex_a));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, tex_b));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_ui_render_pass_max_quads_cap(TestCaseContext *ctx)
{
    MockRhiDevice mock_dev = {0};
    RhiDevice device = {0};
    RhiPipelineHandle pipe = {0};
    RhiSamplerHandle sampler = {0};
    RhiTextureHandle color_tex = {0};
    test_setup_common_ui_objects(ctx, ctx->allocator, &mock_dev, &device, &pipe, &sampler, &color_tex);

    UiCanvasPassDesc pass_desc = {
        .pipeline = pipe, .sampler = sampler, .color_target = color_tex, .max_quads = 20000U
    };
    UiCanvasPass pass = {0};
    TEST_CHECK_OK(ctx, ui_canvas_pass_init(&pass, ctx->allocator, &device, &pass_desc));
    TEST_CHECK_U32_EQ(ctx, pass.max_quads, UI_MAX_QUAD_INDEX_LIMIT);

    TEST_CHECK_OK(ctx, ui_canvas_pass_cleanup(&pass));
    TEST_CHECK_OK(ctx, rhi_device_destroy_texture(&device, color_tex));
    TEST_CHECK_OK(ctx, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(ctx, rhi_device_destroy_pipeline(&device, pipe));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
}

static const TestCaseDesc UI_PASS_CASES[] = {
    { TEST_UI_PASS_CASE_PANEL, test_ui_render_pass_panel_draw },
    { TEST_UI_PASS_CASE_SUBMIT, test_ui_render_pass_submit_and_clear },
    { TEST_UI_PASS_CASE_BATCH, test_ui_render_pass_batch_split },
    { TEST_UI_PASS_CASE_CAP, test_ui_render_pass_max_quads_cap }
};

void test_ui_render_pass_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_UI_PASS_SUITE,
        .cases = UI_PASS_CASES,
        .case_count = sizeof(UI_PASS_CASES) / sizeof(UI_PASS_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
