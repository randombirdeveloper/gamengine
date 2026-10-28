#ifndef TESTS_CONTAINERS_TEST_STRING_INTERN_DEFS_H
#define TESTS_CONTAINERS_TEST_STRING_INTERN_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_STRING_INTERN_SUITE_NAME "containers.string_intern"
#define TEST_CASE_SI_DEDUP_AND_MULTI_PAGE "deduplicates_views_and_preserves_pointers_across_page_growth"
#define TEST_CASE_SI_GUARDS_AND_OOM "rejects_invalid_ids_and_passes_oom_sweep"

#define TEST_SI_TINY_PAGE_BYTES ((size_t)16U)
#define TEST_SI_INIT_CAP ((size_t)2U)
#define TEST_SI_STR_A "shader.sprite_2d"
#define TEST_SI_STR_A_WRAPPED "[shader.sprite_2d]"
#define TEST_SI_STR_B "shader.mesh_3d_pbr"
#define TEST_SI_STR_C "locale.ui.main_menu.start"
#define TEST_SI_STR_D "vfs.mount.assets_bundle"
#define TEST_SI_STR_EMPTY ""
#define TEST_SI_SLICE_START ((size_t)1U)
#define TEST_SI_SLICE_LEN ((size_t)16U)
#define TEST_SI_EXPECTED_FIVE ((size_t)5U)
#define TEST_SI_UNKNOWN_ID ((uint32_t)999U)

#endif
