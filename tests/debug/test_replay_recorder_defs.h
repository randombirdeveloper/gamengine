#ifndef TESTS_DEBUG_TEST_REPLAY_RECORDER_DEFS_H
#define TESTS_DEBUG_TEST_REPLAY_RECORDER_DEFS_H

#include <stdint.h>

#define TEST_SUITE_REPLAY_RECORDER "test_replay_recorder"
#define TEST_CASE_RECORDER_INIT_CLEANUP "test_replay_recorder_init_cleanup"
#define TEST_CASE_RECORDER_RECORD_GROW "test_replay_recorder_record_grow"
#define TEST_CASE_RECORDER_SERIALIZE "test_replay_recorder_serialize"
#define TEST_CASE_RECORDER_INVALID_ARGS "test_replay_recorder_invalid_args"
#define TEST_CASE_RECORDER_OOM "test_replay_recorder_oom"

#define TEST_RECORDER_U32_ZERO 0U
#define TEST_RECORDER_U32_ONE 1U
#define TEST_RECORDER_INIT_CAP 2U
#define TEST_RECORDER_EXTRA_TICKS 5U
#define TEST_RECORDER_SEED 0x12345678ULL
#define TEST_RECORDER_SCANCODE 42U
#define TEST_RECORDER_FAIL_CALL 1ULL
#define TEST_RECORDER_FAIL_SUBSEQ true

#endif
