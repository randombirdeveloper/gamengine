#ifndef TESTS_GAME_TEST_FPS_SCENE_IDENTITY_DEFS_H
#define TESTS_GAME_TEST_FPS_SCENE_IDENTITY_DEFS_H

#define TEST_FPS_SCENE_IDENTITY_SUITE "fps_scene_identity"
#define TEST_FPS_SCENE_IDENTITY_EXACT "fps_scene_identity_exact_u32"
#define TEST_FPS_SCENE_IDENTITY_DUPLICATE "fps_scene_identity_duplicate_nested"
#define TEST_FPS_SCENE_IDENTITY_OVERFLOW "fps_scene_identity_overflow"
#define TEST_FPS_SCENE_IDENTITY_VALID "{\"Entities\":[{\"Id\":16777217,\"InteractPersistentId\":4294967295,\"Children\":[{\"Id\":16777218,\"InteractPersistentId\":4294967294}]}]}"
#define TEST_FPS_SCENE_IDENTITY_DUP_ID "{\"Entities\":[{\"Id\":16777217,\"Children\":[{\"Id\":16777217}]}]}"
#define TEST_FPS_SCENE_IDENTITY_DUP_PID "{\"Entities\":[{\"InteractPersistentId\":17},{\"InteractPersistentId\":17}]}"
#define TEST_FPS_SCENE_IDENTITY_BAD_OVERFLOW "{\"Entities\":[{\"Id\":4294967296}]}"

#endif
