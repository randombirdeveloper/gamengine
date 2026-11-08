#ifndef GAME_FPS_HOSPITAL_DEFS_H
#define GAME_FPS_HOSPITAL_DEFS_H

#include "game/fps_defs.h"

#define FPS_PATH_HOSPITAL_STRUCT "@assets://models/hospital_structure.obj"
#define FPS_HOSPITAL_PROP_KIND_COUNT 2U
#define FPS_HOSPITAL_PROP_MODEL_COUNT 4U
#define FPS_HOSPITAL_PROP_GURNEY 0U
#define FPS_HOSPITAL_PROP_VENDING 1U
#define FPS_HOSPITAL_PROP_FRIDGE 2U
#define FPS_HOSPITAL_PROP_FRIDGE_DOOR 3U
#define FPS_HOSPITAL_PROP_REED_WALL 4U
#define FPS_HOSPITAL_PROP_TRAINING_TARGET 5U
#define FPS_HOSPITAL_PROP_INSTANCE_CAPACITY 32U

#define FPS_REED_WALL_DEFAULT_DIM_X 2.4f
#define FPS_REED_WALL_DEFAULT_DIM_Y 2.5f
#define FPS_REED_WALL_DEFAULT_DIM_Z 0.30f
#define FPS_REED_WALL_DEFAULT_HEALTH 60U
#define FPS_REED_WALL_OFFSET_X (-5.5f)
#define FPS_REED_WALL_OFFSET_Z (-4.5f)
#define FPS_REED_WALL_YAW_DEG 0.0f
#define FPS_REED_WALL_MONSTER_BREACH_RADIUS 1.6f
#define FPS_PERSISTENT_ID_REED_WALL_BASE 900U

#define FPS_FRIDGE_LEAF_DIM_X 1.0f
#define FPS_FRIDGE_LEAF_DIM_Y 1.90f
#define FPS_FRIDGE_LEAF_DIM_Z 0.10f
#define FPS_FRIDGE_HINGE_OFFSET_X (-0.45f)
#define FPS_FRIDGE_HANDLE_OFFSET_X 0.38f
#define FPS_FRIDGE_HANDLE_OFFSET_Z 0.06f
#define FPS_FRIDGE_OPEN_ANGLE_DEG 95.0f

#define FPS_ROOM_NAME_RECEPTION "Reception_Lobby"
#define FPS_ROOM_NAME_TRIAGE "Triage_Emergency"
#define FPS_ROOM_NAME_SURGERY "Surgical_Ward"
#define FPS_ROOM_NAME_ICU "Intensive_Care"
#define FPS_ROOM_NAME_MORGUE "Sublevel_Morgue"
#define FPS_ROOM_NAME_PHARMACY "Pharmacy_Storage"
#define FPS_ROOM_NAME_SECURITY "Security_Station"
#define FPS_ROOM_NAME_QUARANTINE "Quarantine_Wing"

#define FPS_HOSPITAL_DEFAULT_BOUND_MIN ((float)-36.0f)
#define FPS_HOSPITAL_DEFAULT_BOUND_MAX ((float)36.0f)
#define FPS_HOSPITAL_BOUND_MIN_X ((float)-48.0f)
#define FPS_HOSPITAL_BOUND_MAX_X ((float)48.0f)
#define FPS_HOSPITAL_BOUND_MIN_Z ((float)-48.0f)
#define FPS_HOSPITAL_BOUND_MAX_Z ((float)48.0f)
#define FPS_ROOM_COLLISION_MARGIN ((float)4.0f)

#define FPS_DOORWAY_HALF_WIDTH ((float)1.5f)
#define FPS_HOSPITAL_WALL_THICK ((float)0.4f)
#define FPS_HOSPITAL_WALL_HALF_THICK ((float)0.2f)
#define FPS_HOSPITAL_DOOR_HALF_THICK ((float)0.25f)

#define FPS_DOOR_0_X ((float)0.0f)
#define FPS_DOOR_0_Z ((float)-10.0f)
#define FPS_DOOR_1_X ((float)-6.0f)
#define FPS_DOOR_1_Z ((float)-8.0f)
#define FPS_DOOR_2_X ((float)6.0f)
#define FPS_DOOR_2_Z ((float)-8.0f)
#define FPS_DOOR_3_X ((float)-6.0f)
#define FPS_DOOR_3_Z ((float)12.0f)
#define FPS_DOOR_4_X ((float)6.0f)
#define FPS_DOOR_4_Z ((float)12.0f)
#define FPS_DOOR_5_X ((float)-18.0f)
#define FPS_DOOR_5_Z ((float)24.0f)
#define FPS_DOOR_6_X ((float)18.0f)
#define FPS_DOOR_6_Z ((float)24.0f)
#define FPS_DOOR_7_X ((float)0.0f)
#define FPS_DOOR_7_Z ((float)20.0f)

#define FPS_ROOM_EXTENTS_X ((float)10.0f)
#define FPS_ROOM_EXTENTS_Y ((float)4.0f)
#define FPS_ROOM_EXTENTS_Z ((float)8.0f)

#define FPS_ROOM_0_X ((float)0.0f)
#define FPS_ROOM_0_Z ((float)-18.0f)
#define FPS_ROOM_1_X ((float)-16.0f)
#define FPS_ROOM_1_Z ((float)-8.0f)
#define FPS_ROOM_2_X ((float)16.0f)
#define FPS_ROOM_2_Z ((float)-8.0f)
#define FPS_ROOM_3_X ((float)-16.0f)
#define FPS_ROOM_3_Z ((float)12.0f)
#define FPS_ROOM_4_X ((float)16.0f)
#define FPS_ROOM_4_Z ((float)12.0f)
#define FPS_ROOM_5_X ((float)-28.0f)
#define FPS_ROOM_5_Z ((float)24.0f)
#define FPS_ROOM_6_X ((float)28.0f)
#define FPS_ROOM_6_Z ((float)24.0f)
#define FPS_ROOM_7_X ((float)0.0f)
#define FPS_ROOM_7_Z ((float)28.0f)

#endif
