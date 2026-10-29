#ifndef TESTS_BLUEPRINT_TEST_BLUEPRINT_NODE_DEFS_H
#define TESTS_BLUEPRINT_TEST_BLUEPRINT_NODE_DEFS_H

#include <stdint.h>

#define TEST_BP_NODE_SUITE_NAME "blueprint.node"
#define TEST_CASE_BP_NODE_INIT "blueprint_node_init_and_pins"
#define TEST_CASE_BP_NODE_DEFAULT "blueprint_node_pin_default_value"
#define TEST_CASE_BP_NODE_CAPACITY "blueprint_node_pin_capacity"
#define TEST_CASE_BP_NODE_INVALID "blueprint_node_invalid_arguments"

#define TEST_BP_NODE_ID_ONE ((uint32_t)1U)
#define TEST_BP_NODE_SUBTYPE ((uint32_t)42U)
#define TEST_BP_POS_X ((float)100.0f)
#define TEST_BP_POS_Y ((float)200.0f)
#define TEST_BP_PIN_NAME "in_value"
#define TEST_BP_PIN_OUT "out_value"
#define TEST_BP_DEFAULT_F32 ((float)3.14f)

#endif
