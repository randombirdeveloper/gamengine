#ifndef TESTS_EDITOR_TEST_EDITOR_OVERLAY_DEFS_H
#define TESTS_EDITOR_TEST_EDITOR_OVERLAY_DEFS_H

#include <stdint.h>
#include <stddef.h>

#define TEST_EDITOR_OVERLAY_SUITE_NAME "editor.overlay"
#define TEST_CASE_EDITOR_OVERLAY_LIFECYCLE "editor_overlay_lifecycle_and_toggle"
#define TEST_CASE_EDITOR_OVERLAY_KEYS "editor_overlay_keys_and_modes"
#define TEST_CASE_EDITOR_OVERLAY_RENDER "editor_overlay_render"
#define TEST_CASE_EDITOR_OVERLAY_INVALID "editor_overlay_invalid_arguments"
#define TEST_CASE_EDITOR_OVERLAY_UNITY "editor_overlay_unity_features"

#define TEST_OVERLAY_WIDTH (640U)
#define TEST_OVERLAY_HEIGHT (480U)
#define TEST_OVERLAY_PIXELS (640U * 480U)
#define TEST_OVERLAY_ZERO_U32 (0U)
#define TEST_OVERLAY_ZERO_F32 (0.0f)
#define TEST_OVERLAY_MOUSE_X (100.0f)
#define TEST_OVERLAY_MOUSE_Y (50.0f)
#define TEST_OVERLAY_BTN_MODE_X (80.0f)
#define TEST_OVERLAY_BTN_MODE_Y (25.0f)
#define TEST_OVERLAY_BTN_LAYOUT_X (250.0f)
#define TEST_OVERLAY_ASSET_CLICK_Y (600.0f)

#endif
