#ifndef TESTS_EDITOR_TEST_EDITOR_CAMERA_PREVIEW_DEFS_H
#define TESTS_EDITOR_TEST_EDITOR_CAMERA_PREVIEW_DEFS_H

#include <stdint.h>

#define TEST_CAM_PREVIEW_SUITE_NAME "editor.camera_preview"
#define TEST_CASE_CAM_PREVIEW_INIT "editor_camera_preview_init_and_state"
#define TEST_CASE_CAM_PREVIEW_BOUNDS "editor_camera_preview_bounds_and_render"
#define TEST_CASE_CAM_PREVIEW_INVALID "editor_camera_preview_invalid_arguments"

#define TEST_CAM_SLOT 1U
#define TEST_CAM_GEN 1U
#define TEST_CAM_TYPE 1U

#define TEST_CAM_FOV 60.0f
#define TEST_CAM_ASPECT 1.777f
#define TEST_CAM_NEAR 0.1f
#define TEST_CAM_FAR 1000.0f

#define TEST_VP_X 0.0f
#define TEST_VP_Y 0.0f
#define TEST_VP_W 800.0f
#define TEST_VP_H 600.0f

#define TEST_CAM_FB_W 800U
#define TEST_CAM_FB_H 600U
#define TEST_CAM_FB_PIXELS (800U * 600U)

#endif
