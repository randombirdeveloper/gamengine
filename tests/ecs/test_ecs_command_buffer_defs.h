#ifndef TESTS_ECS_TEST_ECS_COMMAND_BUFFER_DEFS_H
#define TESTS_ECS_TEST_ECS_COMMAND_BUFFER_DEFS_H

#define TEST_ECS_CMD_BUFFER_SUITE_NAME "ecs.command_buffer"
#define TEST_CASE_CMD_BUFFER_RECORD_FLUSH "cmd_buffer_record_flush"
#define TEST_CASE_CMD_BUFFER_GROWTH "cmd_buffer_growth"

#define TEST_CMD_INITIAL_CAP (64U)
#define TEST_CMD_GROWTH_COUNT (50U)

#define TEST_CMD_PAYLOAD_X (10.0f)
#define TEST_CMD_PAYLOAD_Y (20.0f)
#define TEST_CMD_COUNT_ZERO ((size_t)0U)
#define TEST_CMD_COUNT_ONE ((size_t)1U)

typedef struct CmdTestPayload {
    float x;
    float y;
} CmdTestPayload;

#endif
