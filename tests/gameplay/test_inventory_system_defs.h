#ifndef TESTS_GAMEPLAY_TEST_INVENTORY_SYSTEM_DEFS_H
#define TESTS_GAMEPLAY_TEST_INVENTORY_SYSTEM_DEFS_H

#include <stdint.h>

#define TEST_INVENTORY_SUITE_NAME "gameplay.inventory"
#define TEST_CASE_INV_ADD "inventory_add_and_stack"
#define TEST_CASE_INV_REMOVE "inventory_remove_and_weight"
#define TEST_CASE_INV_SPLIT "inventory_split_and_swap"
#define TEST_CASE_INV_INVALID "inventory_invalid_arguments"

#define TEST_INV_CAPACITY ((uint32_t)16U)
#define TEST_INV_MAX_WEIGHT ((float)50.0f)
#define TEST_ITEM_ID_POTION ((uint32_t)101U)
#define TEST_ITEM_ID_SWORD ((uint32_t)102U)
#define TEST_ITEM_COUNT_INITIAL ((uint32_t)10U)
#define TEST_ITEM_COUNT_SPLIT ((uint32_t)4U)
#define TEST_ITEM_WEIGHT_POTION ((float)0.5f)

#endif
