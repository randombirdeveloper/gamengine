#ifndef TESTS_INTEGRATION_TEST_VERTICAL_SLICE_DATA_VALIDATION_DEFS_H
#define TESTS_INTEGRATION_TEST_VERTICAL_SLICE_DATA_VALIDATION_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_SUITE_DATA_VALIDATION "integration.vertical_slice_data_validation"
#define TEST_CASE_LOCALE_PARITY "test_vertical_slice_locale_parity"
#define TEST_CASE_MANIFEST_RESOLUTION "test_vertical_slice_manifest_resolution"
#define TEST_CASE_CONFIG_VALIDITY "test_vertical_slice_configs_validity"
#define TEST_CASE_SCENE_VALIDITY "test_vertical_slice_scene_validity"

#define TEST_DATA_VAL_U32_ZERO 0U
#define TEST_DATA_VAL_U32_ONE 1U
#define TEST_DATA_VAL_INITIAL_CAP 32U
#define TEST_DATA_VAL_CONFIG_COUNT 7U
#define TEST_DATA_VAL_EXPECTED_ASSETS 6U

#define TEST_PATH_EN_LOC "data/locales/en-US.loc"
#define TEST_PATH_TR_LOC "data/locales/tr-TR.loc"
#define TEST_PATH_MANIFEST "data/manifests/vertical_slice.manifest"
#define TEST_PATH_SCENE "data/scenes/vertical_slice_2d.scene"

#define TEST_PATH_CFG_AUDIO "data/configs/audio.cfg"
#define TEST_PATH_CFG_ENGINE "data/configs/engine.cfg"
#define TEST_PATH_CFG_INPUT "data/configs/input_bindings.cfg"
#define TEST_PATH_CFG_MEMORY "data/configs/memory.cfg"
#define TEST_PATH_CFG_PHYSICS "data/configs/physics.cfg"
#define TEST_PATH_CFG_RENDERER "data/configs/renderer.cfg"
#define TEST_PATH_CFG_USER "data/configs/user.cfg"

#define TEST_ASSET_HERO_ATLAS "hero_atlas"
#define TEST_ASSET_ARENA_TILEMAP "arena_tilemap"
#define TEST_ASSET_HERO_ANIM "hero_walk_anim"
#define TEST_ASSET_BGM "bgm_theme"
#define TEST_ASSET_COIN_SFX "coin_sfx"
#define TEST_ASSET_UI_FONT "ui_font"

#define TEST_URI_PREFIX_ASSETS "@assets://"

#endif
