#ifndef TESTS_AUDIO_TEST_AUDIO_CLIP_CONVERT_DEFS_H
#define TESTS_AUDIO_TEST_AUDIO_CLIP_CONVERT_DEFS_H

#define TEST_CONVERT_SUITE "audio_clip_convert"
#define TEST_CONVERT_CASE "mono_resampling_duration_stereo_downmix_and_invalid_input"
#define TEST_CONVERT_OOM "resampler_allocation_failure_cleanup"
#define TEST_CONVERT_SOURCE_RATE (44100U)
#define TEST_CONVERT_TARGET_RATE (48000U)
#define TEST_CONVERT_FRAMES (441U)
#define TEST_CONVERT_OUTPUT_COUNT (480U)
#define TEST_CONVERT_SAMPLE (0.5F)
#define TEST_CONVERT_OOM_COUNT (4U)

#endif
