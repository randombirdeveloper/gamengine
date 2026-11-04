#ifndef TEST_GAME_FPS_SCENE_JSON_SCANNER_DEFS_H
#define TEST_GAME_FPS_SCENE_JSON_SCANNER_DEFS_H

#define TEST_FPS_SCENE_JSON_SCANNER_SUITE "fps_scene_json_scanner"
#define TEST_FPS_SCENE_JSON_SCANNER_CASE_FLOAT "scanner_parse_float_scientific"
#define TEST_FPS_SCENE_JSON_SCANNER_CASE_KEYS "scanner_find_key_escaped_and_children"

#define TEST_SCAN_FLOAT_SCI_1 "1.5e-2"
#define TEST_SCAN_FLOAT_SCI_1_VAL 0.015f
#define TEST_SCAN_FLOAT_SCI_2 "2.5e1"
#define TEST_SCAN_FLOAT_SCI_2_VAL 25.0f
#define TEST_SCAN_FLOAT_SCI_3 "-3.0e2"
#define TEST_SCAN_FLOAT_SCI_3_VAL (-300.0f)
#define TEST_SCAN_FLOAT_NORMAL "12.34"
#define TEST_SCAN_FLOAT_NORMAL_VAL 12.34f
#define TEST_SCAN_FLOAT_EPSILON 0.0001f

#define TEST_SCAN_JSON_ESCAPED "{\"Desc\":\"An \\\"escaped\\\" quote\",\"Value\":42}"
#define TEST_SCAN_JSON_CHILDREN "{\"Name\":\"Parent\",\"ScaleX\":2.0,\"Children\":[{\"ScaleX\":99.0}]}"
#define TEST_SCAN_VAL_PARENT 2.0f

#endif
