#ifndef TESTS_CORE_TEST_HASH_FNV1A_DEFS_H
#define TESTS_CORE_TEST_HASH_FNV1A_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_HASH_FNV1A_SUITE_NAME "core.hash_fnv1a"
#define TEST_CASE_FNV1A_EMPTY_AND_NULL "empty_and_null_inputs_return_offset_basis"
#define TEST_CASE_FNV1A_CANONICAL_VECTORS "matches_canonical_ietf_fnv1a_32_and_64_vectors"

#define TEST_FNV_INPUT_SINGLE_A "a"
#define TEST_FNV_INPUT_FOOBAR "foobar"
#define TEST_FNV_FAKE_NONZERO_LEN ((size_t)16U)

#define TEST_FNV32_EXPECTED_A ((uint32_t)0xE40C292CU)
#define TEST_FNV32_EXPECTED_FOOBAR ((uint32_t)0xBF9CF968U)
#define TEST_FNV64_EXPECTED_FOOBAR ((uint64_t)0x85944171F73967E8ULL)

#endif
