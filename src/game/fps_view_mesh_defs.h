#ifndef GAME_FPS_VIEW_MESH_DEFS_H
#define GAME_FPS_VIEW_MESH_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define FPS_VIEW_MESH_SCALE_ZOMBIE ((float)1.8f)
#define FPS_VIEW_MESH_SCALE_AK47 ((float)0.7f)
#define FPS_VIEW_MESH_SCALE_DOOR ((float)2.4f)
#define FPS_VIEW_MESH_SCALE_CHAR ((float)1.8f)
#define FPS_VIEW_MESH_SCALE_TARGET ((float)1.0f)
#define FPS_VIEW_MESH_HALF ((float)0.5f)

#define FPS_VIEW_MESH_COLOR_ZOMBIE ((uint32_t)0xFF556644)
#define FPS_VIEW_MESH_COLOR_CRAWLER ((uint32_t)0xFF428A78)
#define FPS_VIEW_MESH_COLOR_TANK ((uint32_t)0xFF8C4238)
#define FPS_VIEW_MESH_COLOR_GOLEM ((uint32_t)0xFF9C8B7A)
#define FPS_VIEW_MESH_COLOR_MUTANT ((uint32_t)0xFF88A852)
#define FPS_VIEW_MESH_COLOR_BRUTE ((uint32_t)0xFF58829E)
#define FPS_VIEW_MESH_COLOR_AK47 ((uint32_t)0xFF333A44)
#define FPS_VIEW_MESH_COLOR_DOOR ((uint32_t)0xFF445566)
#define FPS_VIEW_MESH_COLOR_CHAR ((uint32_t)0xFF2A5588)
#define FPS_VIEW_MESH_COLOR_TARGET ((uint32_t)0xFFF59E0B)

#define FPS_VIEW_MESH_LIGHT_X ((float)0.577f)
#define FPS_VIEW_MESH_LIGHT_Y ((float)0.577f)
#define FPS_VIEW_MESH_LIGHT_Z ((float)0.577f)
#define FPS_VIEW_MESH_WPN_FWD ((float)0.45f)
#define FPS_VIEW_MESH_WPN_RIGHT ((float)0.16f)
#define FPS_VIEW_MESH_WPN_DOWN ((float)0.14f)
#define FPS_VIEW_MESH_WPN_YAW_OFFSET ((float)90.0f)
#define FPS_VIEW_MESH_EPSILON ((float)0.0001f)
#define FPS_VIEW_MESH_DEG_TO_RAD ((float)(3.14159265f / 180.0f))

#define FPS_VIEW_MESH_VERT_PER_TRI 3U
#define FPS_VIEW_MESH_INDEX_STEP 3U
#define FPS_VIEW_MESH_INDEX_0 0U
#define FPS_VIEW_MESH_INDEX_1 1U
#define FPS_VIEW_MESH_INDEX_2 2U

#define FPS_VIEW_MESH_U32_ZERO 0U
#define FPS_VIEW_MESH_U32_ONE 1U
#define FPS_VIEW_MESH_F32_ZERO 0.0f
#define FPS_VIEW_MESH_F32_ONE 1.0f

#define FPS_PATH_ZOMBIE_OBJ "@assets://models/monster_zombie.obj"
#define FPS_PATH_AK47_OBJ "@assets://models/ak47.obj"
#define FPS_PATH_DOOR_OBJ "@assets://models/hospital_door.obj"
#define FPS_PATH_CHAR_OBJ "@assets://models/character_body.obj"
#define FPS_PATH_TARGET_OBJ "@assets://models/polygon_target.obj"

#endif
