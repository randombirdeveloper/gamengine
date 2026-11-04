#ifndef GAME_FPS_SCENE_BINDINGS_DEFS_H
#define GAME_FPS_SCENE_BINDINGS_DEFS_H

#include "game/fps_defs.h"

#define FPS_COMP_NAME_INTERACTABLE "FpsInteractableComponent"
#define FPS_COMP_NAME_HINGE "FpsHingeComponent"
#define FPS_COMP_NAME_GURNEY "FpsGurneyComponent"
#define FPS_COMP_NAME_TRANSFORM "Transform3D"

#define FPS_SCENE_SCHEMA_VERSION 1U

#define FPS_FIELD_PERSISTENT_ID "persistent_id"
#define FPS_FIELD_ROLE "role"
#define FPS_FIELD_PROFILE_ID "profile_id"
#define FPS_FIELD_ASSET_ID "asset_id"
#define FPS_FIELD_PRIMARY_SOCKET "primary_socket_id"
#define FPS_FIELD_SECONDARY_SOCKET "secondary_socket_id"
#define FPS_FIELD_ROOM_INDEX "room_index"
#define FPS_FIELD_REACH_DISTANCE "reach_distance"
#define FPS_FIELD_LOCAL_BOUNDS "local_bounds_size"
#define FPS_FIELD_IS_ENABLED "is_enabled"

#define FPS_FIELD_DOOR_INDEX "door_index"
#define FPS_FIELD_HINGE_OFFSET "hinge_offset"
#define FPS_FIELD_HANDLE_OFFSET "handle_offset"
#define FPS_FIELD_LEAF_DIMS "leaf_dimensions"
#define FPS_FIELD_CLOSED_ANGLE "closed_angle_deg"
#define FPS_FIELD_OPEN_ANGLE "open_angle_deg"
#define FPS_FIELD_CURRENT_ANGLE "current_angle_deg"
#define FPS_FIELD_OPEN_DIRECTION "open_direction"
#define FPS_FIELD_IS_LOCKED "is_locked"
#define FPS_FIELD_IS_OPEN "is_open"

#define FPS_FIELD_ENTRY_OFFSET "entry_offset"
#define FPS_FIELD_LYING_OFFSET "lying_offset"
#define FPS_FIELD_EXIT_PRIMARY "exit_offset_primary"
#define FPS_FIELD_EXIT_SECONDARY "exit_offset_secondary"
#define FPS_FIELD_LOOK_YAW "look_yaw_deg"
#define FPS_FIELD_MAX_YAW_DELTA "max_yaw_delta_deg"
#define FPS_FIELD_MAX_PITCH_DELTA "max_pitch_delta_deg"
#define FPS_FIELD_OCCUPANT_GEN "occupant_generation"
#define FPS_FIELD_IS_OCCUPIED "is_occupied"

#define FPS_INTERACT_DEFAULT_REACH 2.5f
#define FPS_HINGE_DEFAULT_OPEN_DEG 90.0f
#define FPS_HINGE_DEFAULT_OFFSET_X (-1.3f)
#define FPS_HINGE_HANDLE_OFFSET_X 1.1f
#define FPS_HINGE_HANDLE_OFFSET_Y 1.05f
#define FPS_DOOR_DEFAULT_HEIGHT 4.0f
#define FPS_DOOR_DEFAULT_WIDTH 3.0f
#define FPS_DOOR_DEFAULT_THICK 0.4f

#define FPS_GURNEY_DEFAULT_DIM_X 2.1f
#define FPS_GURNEY_DEFAULT_DIM_Y 0.9f
#define FPS_GURNEY_DEFAULT_DIM_Z 0.9f
#define FPS_VENDING_DEFAULT_DIM_X 1.1f
#define FPS_VENDING_DEFAULT_DIM_Y 2.1f
#define FPS_VENDING_DEFAULT_DIM_Z 0.9f
#define FPS_FRIDGE_DEFAULT_DIM_X 1.0f
#define FPS_FRIDGE_DEFAULT_DIM_Y 2.0f
#define FPS_FRIDGE_DEFAULT_DIM_Z 0.85f

#define FPS_GURNEY_LYING_HEIGHT 1.05f
#define FPS_GURNEY_EXIT_OFFSET_X 1.2f
#define FPS_GURNEY_MAX_YAW_DEG 70.0f
#define FPS_GURNEY_MAX_PITCH_DEG 45.0f

#define FPS_JSON_KEY_ID "Id"
#define FPS_JSON_KEY_NAME "Name"
#define FPS_JSON_KEY_TAG "Tag"
#define FPS_JSON_KEY_POS_X "PosX"
#define FPS_JSON_KEY_POS_Y "PosY"
#define FPS_JSON_KEY_POS_Z "PosZ"
#define FPS_JSON_KEY_ROT_X "RotX"
#define FPS_JSON_KEY_ROT_Y "RotY"
#define FPS_JSON_KEY_ROT_Z "RotZ"
#define FPS_JSON_KEY_SCALE_X "ScaleX"
#define FPS_JSON_KEY_SCALE_Y "ScaleY"
#define FPS_JSON_KEY_SCALE_Z "ScaleZ"
#define FPS_JSON_KEY_MESH_PATH "MeshPath"
#define FPS_JSON_KEY_INTERACT_ROLE "InteractRole"
#define FPS_JSON_KEY_INTERACT_PROFILE "InteractProfile"
#define FPS_JSON_KEY_INTERACT_ASSET "InteractAsset"
#define FPS_JSON_KEY_INTERACT_SOCKET "InteractSocket"
#define FPS_JSON_KEY_INTERACT_SECONDARY_SOCKET "InteractSecondarySocket"
#define FPS_JSON_KEY_INTERACT_REACH "InteractReach"
#define FPS_JSON_KEY_INTERACT_ROOM "InteractRoom"
#define FPS_JSON_KEY_INTERACT_ENABLED "InteractEnabled"
#define FPS_JSON_KEY_INTERACT_BOUNDS_X "InteractBoundsX"
#define FPS_JSON_KEY_INTERACT_BOUNDS_Y "InteractBoundsY"
#define FPS_JSON_KEY_INTERACT_BOUNDS_Z "InteractBoundsZ"
#define FPS_JSON_KEY_HINGE_DOOR_INDEX "HingeDoorIndex"
#define FPS_JSON_KEY_HINGE_LOCKED "HingeLocked"
#define FPS_JSON_KEY_HINGE_OPEN "HingeOpen"
#define FPS_JSON_KEY_HINGE_OPEN_ANGLE "HingeOpenAngle"
#define FPS_JSON_KEY_HINGE_CLOSED_ANGLE "HingeClosedAngle"
#define FPS_JSON_KEY_HINGE_CURRENT_ANGLE "HingeCurrentAngle"
#define FPS_JSON_KEY_HINGE_DIRECTION "HingeDirection"

#define FPS_JSON_KEY_CHILDREN "Children"
#define FPS_JSON_KEY_IS_ACTIVE "IsActive"
#define FPS_JSON_KEY_PERSISTENT_ID "InteractPersistentId"
#define FPS_JSON_KEY_LEGACY_PERSISTENT_ID "PersistentId"
#define FPS_JSON_KEY_HINGE_OFFSET_X "HingeOffsetX"
#define FPS_JSON_KEY_HINGE_OFFSET_Y "HingeOffsetY"
#define FPS_JSON_KEY_HINGE_OFFSET_Z "HingeOffsetZ"
#define FPS_JSON_KEY_HANDLE_OFFSET_X "HandleOffsetX"
#define FPS_JSON_KEY_HANDLE_OFFSET_Y "HandleOffsetY"
#define FPS_JSON_KEY_HANDLE_OFFSET_Z "HandleOffsetZ"
#define FPS_JSON_KEY_LEAF_DIM_X "LeafDimX"
#define FPS_JSON_KEY_LEAF_DIM_Y "LeafDimY"
#define FPS_JSON_KEY_LEAF_DIM_Z "LeafDimZ"
#define FPS_JSON_KEY_OPEN_DIRECTION "OpenDirection"
#define FPS_JSON_KEY_ENTRY_OFFSET_X "EntryOffsetX"
#define FPS_JSON_KEY_ENTRY_OFFSET_Y "EntryOffsetY"
#define FPS_JSON_KEY_ENTRY_OFFSET_Z "EntryOffsetZ"
#define FPS_JSON_KEY_LYING_OFFSET_X "LyingOffsetX"
#define FPS_JSON_KEY_LYING_OFFSET_Y "LyingOffsetY"
#define FPS_JSON_KEY_LYING_OFFSET_Z "LyingOffsetZ"
#define FPS_JSON_KEY_EXIT_PRIMARY_X "ExitPrimaryX"
#define FPS_JSON_KEY_EXIT_PRIMARY_Y "ExitPrimaryY"
#define FPS_JSON_KEY_EXIT_PRIMARY_Z "ExitPrimaryZ"
#define FPS_JSON_KEY_EXIT_SECONDARY_X "ExitSecondaryX"
#define FPS_JSON_KEY_EXIT_SECONDARY_Y "ExitSecondaryY"
#define FPS_JSON_KEY_EXIT_SECONDARY_Z "ExitSecondaryZ"
#define FPS_JSON_KEY_LOOK_YAW "LookYaw"
#define FPS_JSON_KEY_MAX_YAW_DELTA "MaxYawDelta"
#define FPS_JSON_KEY_MAX_PITCH_DELTA "MaxPitchDelta"
#define FPS_JSON_KEY_GURNEY_LYING_Y "GurneyLyingY"
#define FPS_JSON_KEY_GURNEY_EXIT_PRIMARY_X "GurneyExitPrimaryX"
#define FPS_JSON_KEY_GURNEY_EXIT_SECONDARY_X "GurneyExitSecondaryX"
#define FPS_JSON_KEY_GURNEY_MAX_YAW "GurneyMaxYaw"
#define FPS_JSON_KEY_GURNEY_MAX_PITCH "GurneyMaxPitch"
#define FPS_JSON_KEY_GURNEY_OCCUPIED "GurneyOccupied"

#define FPS_JSON_STR_ROLE_DOOR "Door"
#define FPS_JSON_STR_ROLE_FRIDGE "Fridge"
#define FPS_JSON_STR_ROLE_GURNEY "Gurney"
#define FPS_JSON_STR_ROLE_VENDING "Vending"
#define FPS_JSON_STR_ROLE_TARGET "TrainingTarget"
#define FPS_JSON_STR_TAG_DOOR "HospitalDoor"
#define FPS_JSON_STR_TAG_TARGET "PolygonTarget"

#define FPS_JSON_STR_PROF_DOOR "HospitalDoor"
#define FPS_JSON_STR_PROF_QUARANTINE "QuarantineDoor"
#define FPS_JSON_STR_PROF_FRIDGE "MedicalFridge"
#define FPS_JSON_STR_PROF_GURNEY "HospitalGurney"
#define FPS_JSON_STR_PROF_VENDING "VendingMachine"
#define FPS_JSON_STR_PROF_TARGET "TrainingTarget"

#define FPS_JSON_STR_ASSET_DOOR "hospital_door"
#define FPS_JSON_STR_ASSET_GURNEY "hospital_gurney"
#define FPS_JSON_STR_ASSET_VENDING "hospital_vending"
#define FPS_JSON_STR_ASSET_FRIDGE "hospital_fridge"
#define FPS_JSON_STR_ASSET_TARGET "polygon_target"
#define FPS_JSON_STR_QUARANTINE "Quarantine"
#define FPS_JSON_STR_TRUE "true"
#define FPS_JSON_STR_NULL "null"
#define FPS_JSON_STR_SOCKET_DOOR_HANDLE "DoorHandle"
#define FPS_JSON_STR_SOCKET_FRIDGE_HANDLE "FridgeHandle"
#define FPS_JSON_STR_SOCKET_GURNEY_LYING "GurneyLying"
#define FPS_JSON_STR_SOCKET_GURNEY_EXIT_LEFT "GurneyExitLeft"
#define FPS_JSON_STR_SOCKET_GURNEY_EXIT_RIGHT "GurneyExitRight"
#define FPS_JSON_STR_SOCKET_DOOR_HANDLE_EDITOR "door_handle"
#define FPS_JSON_STR_SOCKET_FRIDGE_HANDLE_EDITOR "fridge_handle"
#define FPS_JSON_STR_SOCKET_GURNEY_LYING_EDITOR "gurney_lying"
#define FPS_JSON_STR_SOCKET_GURNEY_EXIT_EDITOR "gurney_exit"
#define FPS_JSON_STR_SOCKET_GURNEY_EXIT_RIGHT_EDITOR "gurney_exit_right"

#define FPS_JSON_CHAR_QUOTE '"'
#define FPS_JSON_CHAR_COLON ':'
#define FPS_JSON_CHAR_COMMA ','
#define FPS_JSON_CHAR_SPACE ' '
#define FPS_JSON_CHAR_BRACE_OPEN '{'
#define FPS_JSON_CHAR_BRACE_CLOSE '}'
#define FPS_JSON_CHAR_BRACKET_OPEN '['
#define FPS_JSON_CHAR_BRACKET_CLOSE ']'
#define FPS_JSON_CHAR_MINUS '-'
#define FPS_JSON_CHAR_PLUS '+'
#define FPS_JSON_CHAR_DOT '.'
#define FPS_JSON_CHAR_EXP_LOWER 'e'
#define FPS_JSON_CHAR_EXP_UPPER 'E'
#define FPS_JSON_CHAR_BACKSLASH '\\'
#define FPS_JSON_CHAR_ZERO '0'
#define FPS_JSON_CHAR_NINE '9'
#define FPS_JSON_DECIMAL_BASE 10.0f
#define FPS_JSON_NULL_LEN 4U
#define FPS_JSON_MAX_ENTITIES 128U

#define FPS_PERSISTENT_ID_DOOR_BASE 100U
#define FPS_PERSISTENT_ID_PROP_BASE 200U

#endif
