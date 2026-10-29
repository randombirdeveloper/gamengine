#ifndef TESTS_INTEGRATION_TEST_HEADLESS_RHI_RENDER_GRAPH_DEFS_H
#define TESTS_INTEGRATION_TEST_HEADLESS_RHI_RENDER_GRAPH_DEFS_H

#define TEST_INTEGRATION_RHI_RG_SUITE "integration.headless_rhi_render_graph"
#define TEST_INTEGRATION_CASE_MULTI_FRAME "headless_multi_frame_cull_sort_and_render"
#define TEST_INTEGRATION_CASE_SHADER_HOT_RELOAD "headless_shader_hot_reload_and_zero_leaks"

#define TEST_RHI_RG_VIEWPORT_W (800.0f)
#define TEST_RHI_RG_VIEWPORT_H (600.0f)
#define TEST_RHI_RG_FRAME_COUNT (3U)
#define TEST_RHI_RG_CAM_Z (10.0f)
#define TEST_RHI_RG_ORTHO_SIZE (10.0f)
#define TEST_RHI_RG_NEAR (0.1f)
#define TEST_RHI_RG_FAR (50.0f)

#define TEST_RHI_RG_CMD_CAP (64U)
#define TEST_RHI_RG_QUEUE_CAP (32U)
#define TEST_RHI_RG_MAT_CAP (16U)

#define TEST_RHI_RG_PASS_NAME "geometry_pass"
#define TEST_RHI_RG_SHADER_URI "@shaders://test_shader.shdr"
#define TEST_RHI_RG_SHADER_NAME "test_shader"

#define TEST_RHI_RG_IN_FRUSTUM_Z (0.0f)
#define TEST_RHI_RG_OUT_FRUSTUM_Z (100.0f)
#define TEST_RHI_RG_BOX_EXTENT (0.5f)

#define TEST_RHI_RG_INDEX_ZERO (0U)
#define TEST_RHI_RG_COUNT_ZERO (0U)
#define TEST_RHI_RG_COUNT_ONE (1U)
#define TEST_RHI_RG_COUNT_TWO (2U)
#define TEST_RHI_RG_COUNT_THREE (3U)

#define TEST_RHI_RG_DRAW_INDEX_COUNT (6U)
#define TEST_RHI_RG_DRAW_INSTANCE_COUNT (1U)

#endif
