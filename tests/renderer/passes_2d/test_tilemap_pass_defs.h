#ifndef TESTS_RENDERER_PASSES_2D_TEST_TILEMAP_PASS_DEFS_H
#define TESTS_RENDERER_PASSES_2D_TEST_TILEMAP_PASS_DEFS_H

#define TEST_TILEMAP_PASS_SUITE "passes_2d.tilemap_pass"
#define TEST_TILEMAP_PASS_CASE_CULL_AND_DRAW "tilemap_pass_chunk_culling_and_draw"
#define TEST_TILEMAP_PASS_CASE_DIRTY_REBUILD "tilemap_pass_dirty_chunk_rebuild"

#define TEST_TP_MAP_W (32U)
#define TEST_TP_MAP_H (32U)
#define TEST_TP_TILE_W (1.0f)
#define TEST_TP_TILE_H (1.0f)
#define TEST_TP_CHUNK_SIZE (16U)
#define TEST_TP_LAYERS (1U)

#define TEST_TP_VIEWPORT_W (800.0f)
#define TEST_TP_VIEWPORT_H (600.0f)
#define TEST_TP_ORTHO_SIZE (20.0f)
#define TEST_TP_CAM_Z (10.0f)
#define TEST_TP_NEAR (0.1f)
#define TEST_TP_FAR (50.0f)

#define TEST_TP_POPULATE_TILE_ID (5U)
#define TEST_TP_MUTATE_TILE_ID (12U)
#define TEST_TP_MAX_CHUNKS (16U)

#define TEST_TP_DRAW_CALL_ONE (1U)
#define TEST_TP_QUEUE_CAP (64U)
#define TEST_TP_CMD_CAP (128U)

#endif
