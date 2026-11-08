#ifndef TEST_GAME_FPS_SCENE_JSON_DEFS_H
#define TEST_GAME_FPS_SCENE_JSON_DEFS_H

#define TEST_FPS_SCENE_JSON_SUITE "fps_scene_json"
#define TEST_FPS_SCENE_JSON_CASE_LOAD "json_load_and_editor_roundtrip"
#define TEST_FPS_SCENE_JSON_CASE_ERRORS "json_invalid_asset_and_unknown_profile"
#define TEST_FPS_SCENE_JSON_CASE_TARGET "json_target_and_duplicate_ids"
#define TEST_FPS_SCENE_JSON_CASE_NESTED "json_nested_transform_and_fields"
#define TEST_FPS_SCENE_JSON_CASE_PARITY_FIXTURE "json_editor_native_parity_fixture"

#define TEST_JSON_ECS_CAPACITY 64U
#define TEST_JSON_LEGACY_SCENE "{\"Name\":\"Legacy\",\"GameModule\":\"fps3d\",\"Entities\":[{\"Id\":1,\"Name\":\"HospitalDoor_QuarantineGate\",\"Tag\":\"HospitalDoor\",\"PosX\":0,\"PosY\":0,\"PosZ\":20,\"MeshPath\":\"@assets://models/hospital_door.obj\"}]}"
#define TEST_JSON_EDITOR_SCENE "{\"Name\":\"Edited\",\"GameModule\":\"fps3d\",\"Entities\":[" \
    "{\"Id\":1,\"Name\":\"Door0\",\"Tag\":\"HospitalDoor\",\"PosX\":1.5,\"PosY\":0,\"PosZ\":-10.0,\"RotY\":0,\"InteractRole\":\"Door\",\"InteractProfile\":\"HospitalDoor\",\"InteractAsset\":\"@assets://models/hospital_door.obj\",\"HingeDoorIndex\":0,\"HingeLocked\":false,\"HingeOpen\":false}," \
    "{\"Id\":2,\"Name\":\"GurneyA\",\"PosX\":-3.0,\"PosY\":0,\"PosZ\":-18.0,\"ScaleX\":1,\"ScaleY\":1,\"ScaleZ\":1,\"InteractRole\":\"Gurney\",\"InteractProfile\":\"HospitalGurney\",\"InteractAsset\":\"@assets://models/hospital_gurney.obj\"}," \
    "{\"Id\":3,\"Name\":\"GurneyB\",\"PosX\":3.0,\"PosY\":0,\"PosZ\":-18.0,\"ScaleX\":1,\"ScaleY\":1,\"ScaleZ\":1,\"InteractRole\":\"Gurney\",\"InteractProfile\":\"HospitalGurney\",\"InteractAsset\":\"@assets://models/hospital_gurney.obj\"}," \
    "{\"Id\":4,\"Name\":\"FridgeA\",\"PosX\":-4.0,\"PosY\":0,\"PosZ\":-15.0,\"ScaleX\":1,\"ScaleY\":1,\"ScaleZ\":1,\"InteractRole\":\"Fridge\",\"InteractProfile\":\"MedicalFridge\",\"InteractAsset\":\"@assets://models/hospital_fridge.obj\"}," \
    "{\"Id\":5,\"Name\":\"FridgeB\",\"PosX\":4.0,\"PosY\":0,\"PosZ\":-15.0,\"ScaleX\":1,\"ScaleY\":1,\"ScaleZ\":1,\"InteractRole\":\"Fridge\",\"InteractProfile\":\"MedicalFridge\",\"InteractAsset\":\"@assets://models/hospital_fridge.obj\"}" \
    "]}"
#define TEST_JSON_BAD_PROFILE "{\"Entities\":[{\"InteractRole\":\"Gurney\",\"InteractProfile\":\"UnknownProfile\",\"InteractAsset\":\"@assets://models/hospital_gurney.obj\"}]}"
#define TEST_JSON_BAD_ROLE "{\"Entities\":[{\"InteractRole\":\"InvalidRole\",\"InteractProfile\":\"HospitalGurney\",\"InteractAsset\":\"@assets://models/hospital_gurney.obj\"}]}"
#define TEST_JSON_BAD_ASSET "{\"Entities\":[{\"InteractRole\":\"Gurney\",\"InteractProfile\":\"HospitalGurney\",\"InteractAsset\":\"@assets://models/missing_unknown.obj\"}]}"
#define TEST_JSON_DUPLICATE_ID "{\"Entities\":[{\"Id\":1,\"InteractRole\":\"Gurney\",\"InteractProfile\":\"HospitalGurney\",\"InteractAsset\":\"@assets://models/hospital_gurney.obj\"},{\"Id\":1,\"InteractRole\":\"Fridge\",\"InteractProfile\":\"MedicalFridge\",\"InteractAsset\":\"@assets://models/hospital_fridge.obj\"}]}"
#define TEST_JSON_DUPLICATE_PID "{\"Entities\":[{\"Id\":1,\"InteractPersistentId\":16777217,\"InteractRole\":\"Gurney\",\"InteractProfile\":\"HospitalGurney\",\"InteractAsset\":\"@assets://models/hospital_gurney.obj\"},{\"Id\":2,\"InteractPersistentId\":16777217,\"InteractRole\":\"Fridge\",\"InteractProfile\":\"MedicalFridge\",\"InteractAsset\":\"@assets://models/hospital_fridge.obj\"}]}"
#define TEST_JSON_EXACT_PID "{\"Entities\":[{\"Id\":16777217,\"InteractPersistentId\":4294967295,\"InteractRole\":\"Gurney\",\"InteractProfile\":\"HospitalGurney\",\"InteractAsset\":\"@assets://models/hospital_gurney.obj\"}]}"
#define TEST_JSON_NESTED "{\"Entities\":[{\"Id\":20,\"PosX\":10,\"PosY\":2,\"PosZ\":0,\"RotY\":90,\"ScaleX\":2,\"ScaleY\":1,\"ScaleZ\":3,\"Children\":[{\"Id\":21,\"InteractPersistentId\":16777217,\"PosX\":1,\"PosY\":3,\"PosZ\":0,\"RotY\":15,\"ScaleX\":0.5,\"ScaleY\":2,\"ScaleZ\":1,\"InteractRole\":\"Gurney\",\"InteractProfile\":\"HospitalGurney\",\"InteractAsset\":\"@assets://models/hospital_gurney.obj\",\"InteractSocket\":\"gurney_lying\",\"InteractSecondarySocket\":\"gurney_exit_right\",\"InteractRoom\":1,\"InteractReach\":4.25,\"InteractBoundsX\":2.5,\"InteractBoundsY\":1.25,\"InteractBoundsZ\":0.75,\"InteractEnabled\":false}]}]}"
#define TEST_JSON_TARGET_SCENE "{\"Entities\":[{\"Id\":10,\"Name\":\"TargetA\",\"Tag\":\"PolygonTarget\",\"PosX\":0,\"PosY\":0,\"PosZ\":22.0,\"InteractRole\":\"TrainingTarget\",\"InteractProfile\":\"TrainingTarget\",\"InteractAsset\":\"@assets://models/polygon_target.obj\"}]}"
#define TEST_JSON_MIXED_SCENE "{\"Entities\":[" \
    "{\"Id\":10,\"Name\":\"TargetA\",\"Tag\":\"PolygonTarget\",\"PosX\":0,\"PosY\":0,\"PosZ\":22.0,\"InteractRole\":\"TrainingTarget\",\"InteractProfile\":\"TrainingTarget\",\"InteractAsset\":\"@assets://models/polygon_target.obj\"}," \
    "{\"Id\":11,\"Name\":\"GurneyCustom\",\"PosX\":-2.0,\"PosY\":0,\"PosZ\":-18.0,\"ScaleX\":1,\"ScaleY\":1,\"ScaleZ\":1,\"InteractRole\":\"Gurney\",\"InteractProfile\":\"HospitalGurney\",\"InteractAsset\":\"@assets://models/hospital_gurney.obj\"}" \
    "]}"

#define TEST_JSON_EXPECTED_PROPS 4U
#define TEST_JSON_EXPECTED_MIXED_PROPS 2U
#define TEST_JSON_EXPECTED_DEFAULT_PLUS_TARGET_PROPS 17U
#define TEST_JSON_DOOR0_X 1.5f
#define TEST_JSON_TARGET_POS_Z 22.0f
#define TEST_JSON_TARGET_PLAYER_Z 20.5f
#define TEST_JSON_TARGET_ROOM_IDX 7U
#define TEST_JSON_EPSILON 0.01f
#define TEST_JSON_EXACT_PERSISTENT_ID UINT32_MAX
#define TEST_JSON_NESTED_PERSISTENT_ID 16777217U
#define TEST_JSON_NESTED_WORLD_X 10.0f
#define TEST_JSON_NESTED_WORLD_Y 5.0f
#define TEST_JSON_NESTED_WORLD_Z (-2.0f)
#define TEST_JSON_NESTED_SCALE_X 1.0f
#define TEST_JSON_NESTED_SCALE_Y 2.0f
#define TEST_JSON_NESTED_SCALE_Z 3.0f
#define TEST_JSON_NESTED_REACH 4.25f
#define TEST_JSON_NESTED_BOUNDS_X 2.5f
#define TEST_JSON_NESTED_BOUNDS_Y 1.25f
#define TEST_JSON_NESTED_BOUNDS_Z 0.75f
#define TEST_JSON_PARITY_ROOT "data/scenes"
#define TEST_JSON_PARITY_SCHEME "fixture"
#define TEST_JSON_PARITY_URI "@fixture://fps_typed_scene_parity.scene"
#define TEST_JSON_PARITY_EXPECTED_PROPS 4U
#define TEST_JSON_PARITY_EXPECTED_GURNEYS 2U
#define TEST_JSON_PARITY_EXPECTED_FRIDGES 2U
#define TEST_JSON_PARITY_DISABLED_PID 16777218U
#define TEST_JSON_PARITY_DOOR_A_X 10.0f
#define TEST_JSON_PARITY_DOOR_A_Z (-2.0f)

#endif
