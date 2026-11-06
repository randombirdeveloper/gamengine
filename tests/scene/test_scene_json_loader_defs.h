#ifndef TESTS_SCENE_TEST_SCENE_JSON_LOADER_DEFS_H
#define TESTS_SCENE_TEST_SCENE_JSON_LOADER_DEFS_H

#include <stddef.h>

#define TEST_SCENE_JSON_SUITE_NAME       "scene.json_loader"
#define TEST_CASE_SCN_JSON_INVALID_ARGS  "scene_json_loader_invalid_args"
#define TEST_CASE_SCN_JSON_EMPTY         "scene_json_loader_empty"
#define TEST_CASE_SCN_JSON_ENTITIES      "scene_json_loader_entities"
#define TEST_CASE_SCN_JSON_VFS           "scene_json_loader_vfs"
#define TEST_CASE_SCN_JSON_NESTED        "scene_json_loader_nested_transform"
#define TEST_CASE_SCN_JSON_CANONICAL     "scene_json_loader_canonical"

#define TEST_SCN_JSON_INITIAL_CAP        ((size_t)64U)
#define TEST_SCN_JSON_EMPTY_ENTITIES     "{\"entities\": []}"
#define TEST_SCN_JSON_SAMPLE_ENTITIES    "{\"entities\": [{\"Name\": \"Hero\", \"Tag\": \"Player\", \"PosX\": 10.0, \"PosY\": 20.0, \"PosZ\": 0.0, \"ScaleX\": 1.0, \"ScaleY\": 1.0, \"ScaleZ\": 1.0, \"ColliderW\": 32.0, \"ColliderH\": 32.0, \"ColliderShape\": \"Box\", \"RigidbodyType\": \"Dynamic\", \"Mass\": 2.0, \"SpriteColor\": \"#FF0000\"}, {\"Name\": \"Cam\", \"PosX\": 0.0, \"PosY\": 0.0, \"PosZ\": -10.0, \"CameraProj\": \"Perspective\", \"CameraFov\": 60.0}]}"
#define TEST_SCN_JSON_EXPECTED_COUNT     ((size_t)2U)
#define TEST_SCN_JSON_NESTED "{\"Entities\":[{\"PosX\":10,\"RotY\":90,\"ScaleX\":2,\"ScaleY\":1,\"ScaleZ\":3,\"Children\":[{\"PosX\":1,\"PosY\":2,\"ScaleX\":0.5,\"ScaleY\":2,\"ScaleZ\":1}]}]}"
#define TEST_SCN_JSON_NESTED_COUNT ((size_t)2U)
#define TEST_SCN_JSON_CHILD_INDEX ((size_t)1U)
#define TEST_SCN_JSON_CHILD_WORLD_X 10.0f
#define TEST_SCN_JSON_CHILD_WORLD_Y 2.0f
#define TEST_SCN_JSON_CHILD_WORLD_Z (-2.0f)
#define TEST_SCN_JSON_CHILD_SCALE_X 1.0f
#define TEST_SCN_JSON_CHILD_SCALE_Y 2.0f
#define TEST_SCN_JSON_CHILD_SCALE_Z 3.0f
#define TEST_SCN_JSON_EPSILON 0.001f
#define TEST_SCN_JSON_EXPECTED_POS_X     10.0f
#define TEST_SCN_JSON_EXPECTED_POS_Y     20.0f
#define TEST_SCN_JSON_EXPECTED_MASS      2.0f
#define TEST_SCN_JSON_EXPECTED_FOV       60.0f
#define TEST_SCN_JSON_VFS_FILE_PATH      "@memory://test_scene.scene"

#define TEST_SCN_JSON_CANONICAL_V3 "{\n  \"SchemaVersion\": 3,\n  \"SceneId\": \"test_slice\",\n  \"Entities\": [\n    {\n      \"EntityId\": 1,\n      \"ParentId\": 0,\n      \"Components\": [\n        {\n          \"Type\": \"Transform3D\",\n          \"Data\": {\"PosX\": 1.0}\n        },\n        {\n          \"Type\": \"UnknownCustom\",\n          \"Data\": {\"power\": 50}\n        }\n      ]\n    },\n    {\n      \"EntityId\": 2,\n      \"ParentId\": 999,\n      \"Components\": []\n    }\n  ]\n}"

#endif
