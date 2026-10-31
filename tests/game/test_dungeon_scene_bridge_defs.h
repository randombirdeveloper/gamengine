#ifndef TESTS_GAME_TEST_DUNGEON_SCENE_BRIDGE_DEFS_H
#define TESTS_GAME_TEST_DUNGEON_SCENE_BRIDGE_DEFS_H

#include <stdint.h>
#include <stddef.h>

#define TEST_BRIDGE_SEED ((uint64_t)42ULL)
#define TEST_BRIDGE_SUITE_NAME "DungeonSceneBridge"
#define TEST_BRIDGE_CASE_APPLY "test_apply_scene_json"
#define TEST_BRIDGE_CASE_INVALID "test_invalid_args"
#define TEST_BRIDGE_EPSILON (0.1f)

#define TEST_BRIDGE_JSON_SAMPLE \
    "{\"Name\":\"DungeonCrawl_Level1\",\"Entities\":[" \
    "{\"Id\":1,\"Name\":\"Dungeon Camera\",\"PosX\":0,\"PosY\":0,\"EnemyType\":null}," \
    "{\"Id\":7,\"Name\":\"Hero\",\"Tag\":\"Player\",\"PosX\":10.0,\"PosY\":-20.0,\"EnemyType\":null}," \
    "{\"Id\":13,\"Name\":\"Enemy_Goblin_A\",\"PosX\":60.0,\"PosY\":40.0,\"EnemyType\":\"Goblin\",\"EnemyHp\":35}," \
    "{\"Id\":17,\"Name\":\"Enemy_Orc_A\",\"PosX\":-80.0,\"PosY\":50.0,\"EnemyType\":\"Orc\",\"EnemyHp\":80}," \
    "{\"Id\":19,\"Name\":\"Boss_Overlord\",\"PosX\":100.0,\"PosY\":-100.0,\"EnemyType\":\"Boss\",\"EnemyHp\":260}," \
    "{\"Id\":10,\"Name\":\"Chest_Wooden\",\"PosX\":-60.0,\"PosY\":30.0,\"ChestType\":\"Tahta Sandik\",\"EnemyType\":null}," \
    "{\"Id\":23,\"Name\":\"Dungeon_Portal\",\"PosX\":120.0,\"PosY\":-120.0,\"EnemyType\":null}," \
    "{\"Id\":24,\"Name\":\"Wall_North\",\"PosX\":0,\"PosY\":150.0,\"ColliderW\":400.0,\"ColliderH\":32.0,\"EnemyType\":null}," \
    "{\"Id\":25,\"Name\":\"SpikeTrap_1\",\"PosX\":30.0,\"PosY\":30.0,\"EnemyType\":null}," \
    "{\"Id\":26,\"Name\":\"SecretWall_North\",\"PosX\":0.0,\"PosY\":90.0,\"WallHp\":3,\"EnemyType\":null}" \
    "]}"

#endif
