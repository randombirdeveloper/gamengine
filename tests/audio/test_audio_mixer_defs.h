#ifndef TESTS_AUDIO_TEST_AUDIO_MIXER_DEFS_H
#define TESTS_AUDIO_TEST_AUDIO_MIXER_DEFS_H

#include <stdint.h>

#define TEST_AUDIO_MIXER_SUITE_NAME "audio.audio_mixer"
#define TEST_CASE_AUDIO_MIXER_PLAY_AND_RENDER "audio_mixer_voices_buses_and_clamping"
#define TEST_CASE_AUDIO_MIXER_MUTE_AND_OOM "audio_mixer_mute_loop_and_oom"

#define TEST_AUDIO_MIXER_FRAMES ((size_t)64U)
#define TEST_AUDIO_SAMPLE_PULSE (0.5f)
#define TEST_AUDIO_TOLERANCE (0.001f)

#endif
