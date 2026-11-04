#ifndef TEST_GAME_FPS_SCENE_JSON_DEFS_H
#define TEST_GAME_FPS_SCENE_JSON_DEFS_H

#define TEST_FPS_SCENE_JSON_SUITE "fps_scene_json"
#define TEST_FPS_SCENE_JSON_CASE_LOAD "json_load_and_editor_roundtrip"
#define TEST_FPS_SCENE_JSON_CASE_ERRORS "json_invalid_asset_and_unknown_profile"
#define TEST_FPS_SCENE_JSON_CASE_TARGET "json_target_and_duplicate_ids"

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
#define TEST_JSON_DUPLICATE_PID "{\"Entities\":[{\"Id\":1,\"PersistentId\":16777217,\"InteractRole\":\"Gurney\",\"InteractProfile\":\"HospitalGurney\",\"InteractAsset\":\"@assets://models/hospital_gurney.obj\"},{\"Id\":2,\"PersistentId\":16777217,\"InteractRole\":\"Fridge\",\"InteractProfile\":\"MedicalFridge\",\"InteractAsset\":\"@assets://models/hospital_fridge.obj\"}]}"
#define TEST_JSON_EXACT_PID "{\"Entities\":[{\"Id\":16777217,\"PersistentId\":4294967295,\"InteractRole\":\"Gurney\",\"InteractProfile\":\"HospitalGurney\",\"InteractAsset\":\"@assets://models/hospital_gurney.obj\"}]}"
#define TEST_JSON_TARGET_SCENE "{\"Entities\":[{\"Id\":10,\"Name\":\"TargetA\",\"Tag\":\"PolygonTarget\",\"PosX\":0,\"PosY\":0,\"PosZ\":22.0,\"InteractRole\":\"TrainingTarget\",\"InteractProfile\":\"TrainingTarget\",\"InteractAsset\":\"@assets://models/polygon_target.obj\"}]}"

#define TEST_JSON_EXPECTED_PROPS 4U
#define TEST_JSON_DOOR0_X 1.5f
#define TEST_JSON_TARGET_POS_Z 22.0f
#define TEST_JSON_EPSILON 0.01f
#define TEST_JSON_EXACT_PERSISTENT_ID UINT32_MAX

#endif
