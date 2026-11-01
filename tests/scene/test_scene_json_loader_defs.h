#ifndef TESTS_SCENE_TEST_SCENE_JSON_LOADER_DEFS_H
#define TESTS_SCENE_TEST_SCENE_JSON_LOADER_DEFS_H

#include <stddef.h>

#define TEST_SCENE_JSON_SUITE_NAME       "scene.json_loader"
#define TEST_CASE_SCN_JSON_INVALID_ARGS  "scene_json_loader_invalid_args"
#define TEST_CASE_SCN_JSON_EMPTY         "scene_json_loader_empty"
#define TEST_CASE_SCN_JSON_ENTITIES      "scene_json_loader_entities"
#define TEST_CASE_SCN_JSON_VFS           "scene_json_loader_vfs"

#define TEST_SCN_JSON_INITIAL_CAP        ((size_t)64U)
#define TEST_SCN_JSON_EMPTY_ENTITIES     "{\"entities\": []}"
#define TEST_SCN_JSON_SAMPLE_ENTITIES    "{\"entities\": [{\"Name\": \"Hero\", \"Tag\": \"Player\", \"PosX\": 10.0, \"PosY\": 20.0, \"PosZ\": 0.0, \"ScaleX\": 1.0, \"ScaleY\": 1.0, \"ScaleZ\": 1.0, \"ColliderW\": 32.0, \"ColliderH\": 32.0, \"ColliderShape\": \"Box\", \"RigidbodyType\": \"Dynamic\", \"Mass\": 2.0, \"SpriteColor\": \"#FF0000\"}, {\"Name\": \"Cam\", \"PosX\": 0.0, \"PosY\": 0.0, \"PosZ\": -10.0, \"CameraProj\": \"Perspective\", \"CameraFov\": 60.0}]}"
#define TEST_SCN_JSON_EXPECTED_COUNT     ((size_t)2U)
#define TEST_SCN_JSON_EXPECTED_POS_X     10.0f
#define TEST_SCN_JSON_EXPECTED_POS_Y     20.0f
#define TEST_SCN_JSON_EXPECTED_MASS      2.0f
#define TEST_SCN_JSON_EXPECTED_FOV       60.0f
#define TEST_SCN_JSON_VFS_FILE_PATH      "@memory://test_scene.scene"

#endif
