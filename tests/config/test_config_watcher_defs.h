#ifndef TESTS_CONFIG_TEST_CONFIG_WATCHER_DEFS_H
#define TESTS_CONFIG_TEST_CONFIG_WATCHER_DEFS_H

#include <stdint.h>

#define TEST_CFG_WATCH_SUITE_NAME "config_watcher"
#define TEST_CASE_CFG_WATCH_HOT_RELOAD_AND_CALLBACK "hot_reload_timestamp_poll_and_callback"
#define TEST_CASE_CFG_WATCH_ROLLBACK_ON_INVALID_AND_OOM "preserve_valid_store_on_bad_reload_and_oom"

#define TEST_CFG_WATCH_SCHEME "config"
#define TEST_CFG_WATCH_FILE "live.cfg"
#define TEST_CFG_WATCH_URI "@config://live.cfg"
#define TEST_CFG_WATCH_KEY_FPS "engine.fps"
#define TEST_CFG_WATCH_DOC_V1 "[engine]\nfps = 60\n"
#define TEST_CFG_WATCH_DOC_V2 "[engine]\nfps = 120\n"
#define TEST_CFG_WATCH_DOC_BAD "[engine]\nfps = 9999\n"

#define TEST_CFG_WATCH_FPS_MIN 30.0
#define TEST_CFG_WATCH_FPS_MAX 240.0
#define TEST_CFG_WATCH_EXP_V1 ((int64_t)60LL)
#define TEST_CFG_WATCH_EXP_V2 ((int64_t)120LL)
#define TEST_CFG_WATCH_PRIO ((int32_t)10)
#define TEST_CFG_WATCH_T1 ((uint64_t)100ULL)
#define TEST_CFG_WATCH_T2 ((uint64_t)200ULL)
#define TEST_CFG_WATCH_T3 ((uint64_t)300ULL)

#endif
