#ifndef TESTS_GAME_TEST_FPS_GAME_MODULE_DEFS_H
#define TESTS_GAME_TEST_FPS_GAME_MODULE_DEFS_H

#include "core/core_defs.h"

#define TEST_FPS_MOD_SUITE_NAME          "game.fps_game_module"
#define TEST_CASE_FPS_MOD_LIFECYCLE      "lifecycle"
#define TEST_CASE_FPS_MOD_GUARDS         "bounds_guards"
#define TEST_CASE_FPS_MOD_OOM            "oom_sweep"
#define TEST_CASE_FPS_MOD_BIND_SCENE     "bind_scene_json_atomic"

#define TEST_FPS_MOD_DELTA               0.0166667f
#define TEST_FPS_MOD_OOM_MAX_CALLS       16U
#define TEST_FPS_MOD_ECS_CAPACITY        1024U

#define TEST_FPS_MOD_JSON_TARGET         "{\"Entities\":[{\"Id\":17,\"Name\":\"TargetA\",\"Tag\":\"PolygonTarget\",\"PosX\":0,\"PosY\":0,\"PosZ\":-16.0,\"InteractRole\":\"TrainingTarget\",\"InteractProfile\":\"TrainingTarget\",\"InteractAsset\":\"@assets://models/polygon_target.obj\",\"InteractPersistentId\":17}]}"
#define TEST_FPS_MOD_JSON_MALFORMED      "{\"Entities\":[{\"Id\":17,\"BadSyntax"
#define TEST_FPS_MOD_JSON_DUP_PID        "{\"Entities\":[{\"Id\":1,\"Name\":\"A\",\"Tag\":\"T\",\"PosX\":0,\"PosY\":0,\"PosZ\":0,\"InteractPersistentId\":17},{\"Id\":2,\"Name\":\"B\",\"Tag\":\"T\",\"PosX\":0,\"PosY\":0,\"PosZ\":0,\"InteractPersistentId\":17}]}"

#endif