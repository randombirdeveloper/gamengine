#ifndef TESTS_ASSETS_TEST_ASSET_REGISTRY_DEFS_H
#define TESTS_ASSETS_TEST_ASSET_REGISTRY_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_REGISTRY_SUITE_NAME "asset.registry"
#define TEST_REGISTRY_CASE_LIFECYCLE "registry_lifecycle_acquire_release_and_hot_reload"
#define TEST_REGISTRY_CASE_GUARDS "registry_invalid_args_and_stale_handles"

#define TEST_REGISTRY_URI_HERO "@assets://hero.bin"
#define TEST_REGISTRY_URI_COIN "@assets://coin.wav"
#define TEST_REGISTRY_NAME_HERO "hero_bin"
#define TEST_REGISTRY_NAME_COIN "coin_wav"

#define TEST_REGISTRY_RAW_ORIGINAL_BYTE (0xAAU)
#define TEST_REGISTRY_RAW_RELOADED_BYTE (0xBBU)
#define TEST_REGISTRY_RAW_LEN (4U)

#endif
