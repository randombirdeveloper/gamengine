#ifndef TESTS_ASSETS_TEST_LOADER_SPRITE_ATLAS_DEFS_H
#define TESTS_ASSETS_TEST_LOADER_SPRITE_ATLAS_DEFS_H

#include <stdint.h>

#define TEST_LOADER_SPRITE_ATLAS_SUITE "assets.loader_sprite_atlas"
#define TEST_LOADER_SPRITE_CASE_NOMINAL "sprite_atlas_load_nominal_and_leak"
#define TEST_LOADER_SPRITE_CASE_CORRUPT "sprite_atlas_corrupt_and_guards"

#define TEST_SPRITE_ATLAS_W (512U)
#define TEST_SPRITE_ATLAS_H (512U)
#define TEST_SPRITE_REGION_COUNT (2U)
#define TEST_SPRITE_TEX_NAME "textures/spritesheet.png"

#define TEST_SPRITE_HERO_NAME "hero_idle"
#define TEST_SPRITE_ENEMY_NAME "enemy_walk"
#define TEST_SPRITE_NONEXIST_NAME "missing_sprite"

#define TEST_SPRITE_HERO_W (32.0f)
#define TEST_SPRITE_HERO_H (32.0f)
#define TEST_SPRITE_ENEMY_W (48.0f)
#define TEST_SPRITE_ENEMY_H (48.0f)

#define TEST_SPRITE_ZERO_U32 (0U)
#define TEST_SPRITE_ONE_U32 (1U)
#define TEST_SPRITE_TWO_U32 (2U)
#define TEST_SPRITE_BUFFER_CAP (512U)

#endif
