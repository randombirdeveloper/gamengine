#ifndef TESTS_CONTAINERS_TEST_HANDLE_DEFS_H
#define TESTS_CONTAINERS_TEST_HANDLE_DEFS_H

#include <stdint.h>

#define TEST_HANDLE_SUITE_NAME "containers.handle"
#define TEST_CASE_HANDLE_VALIDITY_AND_EQUALITY "validates_generation_and_resource_type_matching"
#define TEST_CASE_HANDLE_WRAP_AND_PACKING "wraps_generation_past_zero_and_roundtrips_u64_pack"

#define TEST_HANDLE_TYPE_TEXTURE ((uint16_t)7U)
#define TEST_HANDLE_TYPE_BUFFER ((uint16_t)9U)
#define TEST_HANDLE_SLOT_SAMPLE ((uint32_t)0x12345678U)
#define TEST_HANDLE_GEN_SAMPLE ((uint16_t)42U)
#define TEST_HANDLE_GEN_NEXT ((uint16_t)43U)

#endif
