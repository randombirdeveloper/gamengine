#ifndef TESTS_SCENE_TEST_SCENE_MIGRATION_REGISTRY_DEFS_H
#define TESTS_SCENE_TEST_SCENE_MIGRATION_REGISTRY_DEFS_H

#define TEST_SCENE_MIGRATION_SUITE "scene.migration_registry"
#define TEST_SCENE_MIGRATION_DETECT "detect_versions"
#define TEST_SCENE_MIGRATION_UPGRADE_V1 "upgrade_v1_to_v3"
#define TEST_SCENE_MIGRATION_UPGRADE_V2 "upgrade_v2_to_v3"
#define TEST_SCENE_MIGRATION_IDEMPOTENT "v3_remains_v3"
#define TEST_SCENE_MIGRATION_INVALID "invalid_arguments"

#define TEST_SCENE_MIGRATION_V1_JSON "[{\"id\":1}]"
#define TEST_SCENE_MIGRATION_V2_JSON "{\"SchemaVersion\":2,\"Entities\":[{\"id\":1}]}"
#define TEST_SCENE_MIGRATION_V3_JSON "{\n  \"SchemaVersion\": 3,\n  \"SceneId\": \"test_lvl\",\n  \"Entities\": [{\"id\":1}]\n}\n"

#endif
