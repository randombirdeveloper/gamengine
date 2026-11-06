#ifndef TESTS_GAME_TEST_FPS_UI_RENDERER_DEFS_H
#define TESTS_GAME_TEST_FPS_UI_RENDERER_DEFS_H

#define TEST_FPS_UI_RENDERER_SUITE "game.fps_ui_renderer"
#define TEST_FPS_UI_CASE_INIT "fps_ui_renderer_init_cleanup"
#define TEST_FPS_UI_CASE_NOMINAL "fps_ui_renderer_nominal_hud"
#define TEST_FPS_UI_CASE_RESIZE "fps_ui_renderer_resize_restore"
#define TEST_FPS_UI_CASE_BATCH "fps_ui_renderer_batch_splitting"
#define TEST_FPS_UI_CASE_NULL "fps_ui_renderer_null_guards"
#define TEST_FPS_UI_CASE_OOM "fps_ui_renderer_oom_sweep"
#define TEST_FPS_UI_CASE_ZERO_HEAP "fps_ui_renderer_zero_heap"

#define TEST_FPS_UI_FRAME_COUNT 100U

#define TEST_FPS_UI_SCREEN_W 1920.0f
#define TEST_FPS_UI_SCREEN_H 1080.0f
#define TEST_FPS_UI_RESIZE_W 1280.0f
#define TEST_FPS_UI_RESIZE_H 720.0f
#define TEST_FPS_UI_TEX_DIM 64U
#define TEST_FPS_UI_OOM_LIMIT 64U

#define TEST_FPS_UI_GLYPH_COUNT 128U
#define TEST_FPS_UI_GLYPH_W 10.0f
#define TEST_FPS_UI_GLYPH_H 16.0f
#define TEST_FPS_UI_GLYPH_ADV 12.0f
#define TEST_FPS_UI_ATLAS_DIM 512U
#define TEST_FPS_UI_FONT_SIZE 16.0f
#define TEST_FPS_UI_CMD_CAP 256U
#define TEST_FPS_UI_EPSILON 0.001f
#define TEST_FPS_UI_U32_ZERO 0U
#define TEST_FPS_UI_U32_TWO 2U
#define TEST_FPS_UI_MAG_NEXT 29U
#define TEST_FPS_UI_TINY_QUAD_CAP 2U

#define TEST_FPS_UI_FROZEN_DELTA (0.0F)
#endif
