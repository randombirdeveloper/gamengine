#ifndef TESTS_ASSETS_TEST_ASSET_MANIFEST_DEFS_H
#define TESTS_ASSETS_TEST_ASSET_MANIFEST_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_MANIFEST_SUITE_NAME "asset.manifest"
#define TEST_MANIFEST_CASE_PARSE "manifest_parse_text_and_lookup"
#define TEST_MANIFEST_CASE_OOM "manifest_invalid_args_and_oom"

#define TEST_MANIFEST_SAMPLE_TEXT \
"[asset.hero_data]\n" \
"type = \"raw_binary\"\n" \
"uri = \"@assets://data/hero.bin\"\n\n" \
"[asset.coin_sfx]\n" \
"type = \"audio_wav\"\n" \
"uri = \"@assets://audio/coin.wav\"\n" \
"dependencies = [\"asset.hero_data\"]\n"

#define TEST_MANIFEST_NAME_HERO "hero_data"
#define TEST_MANIFEST_NAME_COIN "coin_sfx"
#define TEST_MANIFEST_NAME_NONEXISTENT "ghost_asset"

#define TEST_MANIFEST_EXPECTED_COUNT (2U)
#define TEST_MANIFEST_EXPECTED_DEPS (1U)
#define TEST_MANIFEST_INITIAL_CAP (2U)
#define TEST_MANIFEST_OOM_MAX_ATTEMPTS (10U)

#endif
