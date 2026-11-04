#ifndef RENDERER_TEST_TRACER_PASS_DEFS_H
#define RENDERER_TEST_TRACER_PASS_DEFS_H

#define TEST_TRACER_PASS_SUITE "renderer.tracer_pass"
#define TEST_TRACER_PASS_CASE_RECORD "tracer_pass_records_draws"
#define TEST_TRACER_PASS_CASE_EMPTY "tracer_pass_empty_zero_draws"
#define TEST_TRACER_PASS_CASE_ZERO_LEN "tracer_pass_zero_length_skipped"
#define TEST_TRACER_PASS_CASE_INVALID "tracer_pass_invalid_args"
#define TEST_TRACER_PASS_CASE_BATCH "tracer_pass_batch_shotgun"
#define TEST_TRACER_PASS_CASE_ALPHA_ADD "tracer_pass_alpha_additive_split"
#define TEST_TRACER_PASS_CASE_QUAD "tracer_pass_quad_index_count"

#define TEST_TRACER_PASS_BUFFER_SIZE 8192U
#define TEST_TRACER_PASS_INDEX_COUNT 36U
#define TEST_TRACER_PASS_QUAD_INDICES 6U
#define TEST_TRACER_PASS_CMD_CAP 64U
#define TEST_TRACER_PASS_ORIGIN_Z (0.0f)
#define TEST_TRACER_PASS_TARGET_Z (10.0f)
#define TEST_TRACER_PASS_FLASH_SCALE (0.2f)
#define TEST_TRACER_PASS_PARTICLE_SCALE (0.05f)
#define TEST_TRACER_PASS_SHOTGUN_PELLETS 8U

#endif
