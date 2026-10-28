#ifndef TESTS_SCENE_TEST_SCENE_MANAGER_DEFS_H
#define TESTS_SCENE_TEST_SCENE_MANAGER_DEFS_H

#define TEST_MGR_ENTITY_CAPACITY (32U)
#define TEST_MGR_SCHEMA_VERSION (1U)

#define TEST_MGR_SCENE_PATH "@scenes://test_level.scene"
#define TEST_MGR_SCENE_NAME "test_level"

#define TEST_MGR_SUITE_NAME "scene.manager"
#define TEST_MGR_CASE_LIFECYCLE "scene_manager_lifecycle_and_vfs"
#define TEST_MGR_CASE_GUARDS "scene_manager_guards"
#define TEST_MGR_CASE_COUNT (2U)

#define TEST_MGR_POS_X (42.0f)
#define TEST_MGR_POS_Y (84.0f)
#define TEST_MGR_POS_Z (126.0f)
#define TEST_MGR_EPSILON (0.001f)

#define TEST_MGR_FIELD_POS "position"
#define TEST_MGR_FIELD_ROT "rotation"
#define TEST_MGR_FIELD_SCALE "scale"

#endif
