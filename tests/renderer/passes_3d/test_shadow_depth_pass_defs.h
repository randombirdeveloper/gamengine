#ifndef TESTS_RENDERER_PASSES_3D_TEST_SHADOW_DEPTH_PASS_DEFS_H
#define TESTS_RENDERER_PASSES_3D_TEST_SHADOW_DEPTH_PASS_DEFS_H

#define TEST_SHADOW_PASS_SUITE_NAME "passes_3d.shadow_depth_pass"
#define TEST_SHADOW_PASS_CASE_LIFECYCLE "shadow_depth_pass_lifecycle_and_calc"
#define TEST_SHADOW_PASS_CASE_EXECUTE "shadow_depth_pass_execute_and_guards"

#define TEST_SHADOW_RES (1024U)
#define TEST_SHADOW_QUEUE_CAP (16U)
#define TEST_SHADOW_CMD_CAP (32U)
#define TEST_SHADOW_BOX_MIN (-10.0f)
#define TEST_SHADOW_BOX_MAX (10.0f)
#define TEST_SHADOW_DIR_X (0.577f)
#define TEST_SHADOW_DIR_Y (-0.577f)
#define TEST_SHADOW_DIR_Z (0.577f)

#endif
