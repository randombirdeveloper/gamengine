#ifndef TESTS_RENDERER_PASSES_3D_TEST_FORWARD_LIT_PASS_DEFS_H
#define TESTS_RENDERER_PASSES_3D_TEST_FORWARD_LIT_PASS_DEFS_H

#define TEST_FORWARD_PASS_SUITE_NAME "passes_3d.forward_lit_pass"
#define TEST_FORWARD_PASS_CASE_LIFECYCLE "forward_lit_pass_lifecycle_and_ambient"
#define TEST_FORWARD_PASS_CASE_EXECUTE "forward_lit_pass_execute_and_guards"

#define TEST_FWD_VIEWPORT_W (1280U)
#define TEST_FWD_VIEWPORT_H (720U)
#define TEST_FWD_QUEUE_CAP (16U)
#define TEST_FWD_CMD_CAP (32U)
#define TEST_FWD_AMBIENT_R (0.2f)
#define TEST_FWD_AMBIENT_G (0.2f)
#define TEST_FWD_AMBIENT_B (0.3f)
#define TEST_FWD_AMBIENT_INTENSITY (0.5f)
#define TEST_FWD_EPSILON (0.001f)
#define TEST_FWD_BAD_NEG (-1.0f)

#endif
