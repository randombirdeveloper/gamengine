#ifndef TESTS_RENDERER_RHI_TEST_RHI_CMD_LIST_DEFS_H
#define TESTS_RENDERER_RHI_TEST_RHI_CMD_LIST_DEFS_H

#include <stdint.h>

#define TEST_CMD_INITIAL_CAP (4U)
#define TEST_CMD_GROW_COUNT (10U)
#define TEST_CMD_COUNT_TWO (2U)

#define TEST_CMD_SLOT_ZERO (0U)
#define TEST_CMD_SLOT_ONE (1U)
#define TEST_CMD_OFFSET_ZERO (0U)
#define TEST_CMD_SIZE_BYTES (64U)

#define TEST_CMD_VERTEX_COUNT (3U)
#define TEST_CMD_INSTANCE_COUNT (1U)
#define TEST_CMD_INDEX_COUNT (6U)

#define TEST_CMD_GEN_VALID (1U)

#define TEST_RHI_CMD_LIST_SUITE_NAME "rhi_cmd_list"
#define TEST_RHI_CMD_LIST_CASE_LIFECYCLE "rhi_cmd_list_lifecycle_and_guards"
#define TEST_RHI_CMD_LIST_CASE_RENDER_PASS "rhi_cmd_list_render_pass_state"
#define TEST_RHI_CMD_LIST_CASE_RECORD_GROW "rhi_cmd_list_record_and_grow"

#endif
