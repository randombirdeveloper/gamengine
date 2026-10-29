#ifndef TESTS_BLUEPRINT_TEST_BLUEPRINT_VM_DEFS_H
#define TESTS_BLUEPRINT_TEST_BLUEPRINT_VM_DEFS_H

#include <stdint.h>

#define TEST_BP_VM_SUITE_NAME "blueprint.vm"
#define TEST_CASE_BP_VM_ARITH "blueprint_vm_init_and_arithmetic"
#define TEST_CASE_BP_VM_ACTION "blueprint_vm_action_callback"
#define TEST_CASE_BP_VM_VARS "blueprint_vm_variables_and_reset"
#define TEST_CASE_BP_VM_INVALID "blueprint_vm_invalid_arguments"

#define TEST_VM_ACTION_PRINT ((uint32_t)10U)
#define TEST_VM_MAX_STEPS ((uint32_t)100U)
#define TEST_VM_VAL_A ((float)15.0f)
#define TEST_VM_VAL_B ((float)25.0f)
#define TEST_VM_VAL_SUM ((float)40.0f)

#endif
