#ifndef TESTS_ASSETS_TEST_LOADER_TILEMAP_DEFS_H
#define TESTS_ASSETS_TEST_LOADER_TILEMAP_DEFS_H

#define TEST_LOADER_TILEMAP_SUITE "assets.loader_tilemap"
#define TEST_LOADER_TILEMAP_CASE_NOMINAL "tilemap_load_nominal_and_leak"
#define TEST_LOADER_TILEMAP_CASE_CORRUPT "tilemap_corrupt_and_guards"

#define TEST_TMAP_W (16U)
#define TEST_TMAP_H (16U)
#define TEST_TMAP_TILE_W (32.0f)
#define TEST_TMAP_TILE_H (32.0f)
#define TEST_TMAP_LAYERS (2U)
#define TEST_TMAP_TILESET_NAME "textures/tilemap_tiles.png"

#define TEST_TMAP_SAMPLE_TILE_ID (42U)
#define TEST_TMAP_SAMPLE_X (4U)
#define TEST_TMAP_SAMPLE_Y (7U)
#define TEST_TMAP_SAMPLE_LAYER (1U)

#define TEST_TMAP_OOB_X (999U)
#define TEST_TMAP_ZERO_U32 (0U)
#define TEST_TMAP_BUFFER_CAP (4096U)

#endif
