#ifndef AUDIO_BACKEND_MOCK_TEST_MOCK_AUDIO_BACKEND_DEFS_H
#define AUDIO_BACKEND_MOCK_TEST_MOCK_AUDIO_BACKEND_DEFS_H

#include <stdint.h>

#define TEST_MOCK_AUDIO_SUITE_NAME "audio.mock_audio_backend"
#define TEST_CASE_MOCK_AUDIO_LIFECYCLE "mock_audio_submit_frames_and_playback_control"
#define TEST_CASE_MOCK_AUDIO_OOM "mock_audio_oom_and_boundary_checks"

#define TEST_MOCK_AUDIO_FRAMES ((size_t)256U)
#define TEST_MOCK_AUDIO_SAMPLE_VAL (0.75f)
#define TEST_MOCK_AUDIO_TOLERANCE (0.0001f)

#endif
