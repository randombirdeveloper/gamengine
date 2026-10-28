#ifndef TESTS_INTEGRATION_TEST_HEADLESS_PLATFORM_INPUT_AUDIO_DEFS_H
#define TESTS_INTEGRATION_TEST_HEADLESS_PLATFORM_INPUT_AUDIO_DEFS_H

#include <stdint.h>

#define TEST_INT_PLAT_SUITE_NAME "integration.headless_platform_input_audio"
#define TEST_CASE_INT_PLAT_PIPELINE "headless_events_to_actions_and_spatial_sound"
#define TEST_CASE_INT_PLAT_OOM_SWEEP "headless_platform_input_audio_full_oom_sweep"

#define TEST_INT_PLAT_SAMPLE_COUNT ((size_t)256U)
#define TEST_INT_PLAT_SAMPLE_VAL (0.8f)
#define TEST_INT_PLAT_EMITTER_X (15.0f)
#define TEST_INT_PLAT_EMITTER_Z (5.0f)
#define TEST_INT_PLAT_OOM_MAX_CALLS ((uint64_t)40ULL)

#define TEST_INT_PLAT_STR_JUMP "jump"
#define TEST_INT_PLAT_STR_MOVE "move"
#define TEST_INT_PLAT_STR_MOVE3D "move_3d"
#define TEST_INT_PLAT_VFS_INPUT_CFG "@config://input_bindings.cfg"
#define TEST_INT_PLAT_KEY_SPACE_PROMPT "input.bindings.key_space"
#define TEST_INT_PLAT_PROMPT_EN "Space"
#define TEST_INT_PLAT_PROMPT_TR "Bo\xC5\x9Fluk"
#define TEST_INT_PLAT_LOCALE_TR "tr-TR"
#define TEST_INT_PLAT_LOCALE_EN "en-US"

#endif
