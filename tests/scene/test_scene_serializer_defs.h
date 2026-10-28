#ifndef TESTS_SCENE_TEST_SCENE_SERIALIZER_DEFS_H
#define TESTS_SCENE_TEST_SCENE_SERIALIZER_DEFS_H

#define TEST_SER_ENTITY_CAPACITY (64U)
#define TEST_SER_SCHEMA_VERSION (1U)

#define TEST_SER_PARENT_POS_X (100.0f)
#define TEST_SER_PARENT_POS_Y (200.0f)
#define TEST_SER_PARENT_POS_Z (300.0f)

#define TEST_SER_CHILD_POS_X (10.0f)
#define TEST_SER_CHILD_POS_Y (20.0f)
#define TEST_SER_CHILD_POS_Z (30.0f)

#define TEST_SER_EPSILON (0.0001f)

#define TEST_SER_SUITE_NAME "scene.serializer"
#define TEST_SER_CASE_SAVE_LOAD "serializer_save_and_load_buffer"
#define TEST_SER_CASE_CORRUPT "serializer_corrupt_and_guards"
#define TEST_SER_CASE_COUNT (2U)

#define TEST_SER_SCENE_NAME "test_scene"

#define TEST_SER_FIELD_POS "position"
#define TEST_SER_FIELD_ROT "rotation"
#define TEST_SER_FIELD_SCALE "scale"

#define TEST_SER_FIELD_PARENT "parent"
#define TEST_SER_FIELD_FIRST_CHILD "first_child"
#define TEST_SER_FIELD_NEXT_SIBLING "next_sibling"
#define TEST_SER_FIELD_DEPTH "depth_level"

#endif
