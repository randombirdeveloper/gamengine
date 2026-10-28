#ifndef TESTS_CONFIG_TEST_CONFIG_STORE_DEFS_H
#define TESTS_CONFIG_TEST_CONFIG_STORE_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_CFG_STORE_SUITE_NAME "config_store"
#define TEST_CASE_CFG_STORE_TYPED_CRUD "typed_set_overwrite_and_getters"
#define TEST_CASE_CFG_STORE_MISMATCH_AND_OOM "type_mismatch_missing_and_oom"

#define TEST_CFG_KEY_VSYNC "renderer.rhi.vsync"
#define TEST_CFG_KEY_WIDTH "renderer.window.width"
#define TEST_CFG_KEY_HZ "engine.loop.hz"
#define TEST_CFG_KEY_TITLE "renderer.window.title"
#define TEST_CFG_KEY_GRAVITY "physics.gravity"
#define TEST_CFG_KEY_LAYERS "physics.layers"
#define TEST_CFG_KEY_MISSING "nonexistent.key"

#define TEST_CFG_VAL_WIDTH_1 ((int64_t)1280LL)
#define TEST_CFG_VAL_WIDTH_2 ((int64_t)1920LL)
#define TEST_CFG_VAL_HZ 60.0
#define TEST_CFG_VAL_TITLE "Syrox Engine"
#define TEST_CFG_GRAV_X 0.0
#define TEST_CFG_GRAV_Y (-9.81)
#define TEST_CFG_GRAV_Z 0.0
#define TEST_CFG_ARRAY_LEN ((size_t)2U)
#define TEST_CFG_ELEM_A ((int64_t)10LL)
#define TEST_CFG_ELEM_B ((int64_t)20LL)

#endif
