#ifndef TESTS_INTEGRATION_TEST_ECS_SCENE_ASSET_ROUNDTRIP_DEFS_H
#define TESTS_INTEGRATION_TEST_ECS_SCENE_ASSET_ROUNDTRIP_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_ROUNDTRIP_SUITE_NAME "integration.ecs_scene_asset_roundtrip"
#define TEST_ROUNDTRIP_CASE_VFS "scene_asset_roundtrip_vfs_resolve"
#define TEST_ROUNDTRIP_CASE_50K "hierarchy_propagation_50k_scale"

#define TEST_RT_50K_ROOT_COUNT (5000U)
#define TEST_RT_50K_CHILDREN_PER_ROOT (3U)
#define TEST_RT_50K_GRANDCHILDREN_PER_CHILD (2U)
#define TEST_RT_50K_TOTAL_ENTITIES (50000U)

#define TEST_RT_SMALL_ENTITY_CAPACITY (64U)
#define TEST_RT_50K_ENTITY_CAPACITY (65536U)

#define TEST_RT_SCHEMA_VERSION (1U)
#define TEST_RT_COMP_TRANSFORM "Transform3D"
#define TEST_RT_COMP_HIERARCHY "HierarchyComponent"
#define TEST_RT_COMP_WORLD_TF "WorldTransform"
#define TEST_RT_COMP_ASSET_REF "AssetRef"

#define TEST_RT_ASSET_HERO_NAME "hero_texture"
#define TEST_RT_ASSET_HERO_URI "@assets://hero.bin"
#define TEST_RT_SCENE_URI "@scenes://world.scene"

#define TEST_RT_POS_X (10.0f)
#define TEST_RT_POS_Y (20.0f)
#define TEST_RT_POS_Z (30.0f)

#define TEST_RT_CHILD_OFFSET_X (1.0f)
#define TEST_RT_CHILD_OFFSET_Y (2.0f)
#define TEST_RT_CHILD_OFFSET_Z (3.0f)

#define TEST_RT_EXPECTED_WORLD_X (11.0f)
#define TEST_RT_EXPECTED_WORLD_Y (22.0f)
#define TEST_RT_EXPECTED_WORLD_Z (33.0f)

#define TEST_RT_NEAR_EPSILON (0.001f)
#define TEST_RT_SAMPLE_ROOT (42U)
#define TEST_RT_SAMPLE_WORLD_X (42.0f)
#define TEST_RT_SAMPLE_WORLD_Y (10.0f)
#define TEST_RT_SAMPLE_WORLD_Z (10.0f)
#define TEST_RT_FLOAT_ZERO (0.0f)

#endif
