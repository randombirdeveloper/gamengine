#ifndef TESTS_RENDERER_CORE_TEST_RENDER_QUEUE_DEFS_H
#define TESTS_RENDERER_CORE_TEST_RENDER_QUEUE_DEFS_H

#define TEST_RENDER_QUEUE_SUITE_NAME "renderer_core.render_queue"
#define TEST_RENDER_QUEUE_CASE_SORT "render_queue_sort_ordering"
#define TEST_RENDER_QUEUE_CASE_GROWTH "render_queue_growth_and_guards"

#define TEST_RQ_INIT_CAP (2U)
#define TEST_RQ_LAYER_BG (0U)
#define TEST_RQ_LAYER_WORLD (1U)
#define TEST_RQ_LAYER_FG (2U)

#define TEST_RQ_TRANS_OPAQUE (0U)
#define TEST_RQ_TRANS_ALPHA (1U)

#define TEST_RQ_DEPTH_ZERO (0U)
#define TEST_RQ_DEPTH_MID (50U)
#define TEST_RQ_DEPTH_FAR (100U)

#define TEST_RQ_MAT_A (1U)
#define TEST_RQ_MAT_B (2U)
#define TEST_RQ_TIE_A (10U)
#define TEST_RQ_TIE_B (20U)

#define TEST_RQ_PUSH_COUNT (16U)
#define TEST_RQ_INVALID_INDEX (9999U)

#endif
