#ifndef TESTS_EDITOR_TEST_EDITOR_COMPONENT_MODAL_DEFS_H
#define TESTS_EDITOR_TEST_EDITOR_COMPONENT_MODAL_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_COMPONENT_MODAL_SUITE_NAME "editor.component_modal"
#define TEST_CASE_MODAL_INIT "editor_component_modal_init_and_entries"
#define TEST_CASE_MODAL_FILTER "editor_component_modal_filter_and_select"
#define TEST_CASE_MODAL_CONFIRM "editor_component_modal_confirm_and_close"
#define TEST_CASE_MODAL_INVALID "editor_component_modal_invalid_arguments"

#define TEST_MODAL_SPAWN_X 150.0f
#define TEST_MODAL_SPAWN_Y 200.0f
#define TEST_MODAL_FILTER_COLLIDER "Collider"
#define TEST_MODAL_FILTER_LIGHT "Light"
#define TEST_MODAL_FILTER_NONE "NonExistent"

#define TEST_MODAL_COLLIDER_COUNT ((size_t)2U)
#define TEST_MODAL_LIGHT_COUNT ((size_t)2U)
#define TEST_MODAL_ZERO_COUNT ((size_t)0U)

#endif
