#ifndef GAME_FPS_GPU_VIEW_DEFS_H
#define GAME_FPS_GPU_VIEW_DEFS_H

#define FPS_GPU_MESH_COUNT 28U
#define FPS_GPU_PROP_START 13U
#define FPS_GPU_PROP_COLOR 0xFF92A3ADU
#define FPS_GPU_REED_WALL_COLOR 0xFFD9B35AU
#define FPS_GPU_DOOR_COLOR 0xFFFFFFFFU
#define FPS_GPU_LOCKED_DOOR_COLOR 0xFFB83B3BU
#define FPS_GPU_SWITCH_LIT_COLOR 0xFF30E050U
#define FPS_GPU_SWITCH_DARK_COLOR 0xFFE03030U
#define FPS_GPU_SWITCH_CASE_COLOR 0xFFCCD0CAU
#define FPS_GPU_THERMAL_FRAGMENT_SHADER "@shaders://spirv/fps_thermal.frag.spv"
#define FPS_GPU_ROOM_FLOOR_COLORS { \
    0xFF5A4632U, 0xFF2E5B5AU, 0xFF2C5E3BU, 0xFF294A6BU, \
    0xFF4A3260U, 0xFF5E5428U, 0xFF632D32U, 0xFF6B3B1EU}
#define FPS_GPU_ROOM_WALL_COLORS { \
    0xFF8C7355U, 0xFF4C8583U, 0xFF488A5BU, 0xFF46759EU, \
    0xFF704E8CU, 0xFF8C7E3EU, 0xFF94494FU, 0xFFA35C2EU}
#define FPS_GPU_ROOM_CEILING_COLORS { \
    0xFF9E8B70U, 0xFF6BA3A0U, 0xFF68A87AU, 0xFF6897C2U, \
    0xFF8F6DABU, 0xFFAB9C5AU, 0xFFB0666CU, 0xFFC47B45U}
#define FPS_GPU_PROP_MODEL_COLORS {0xFF7CC4D9U, 0xFFE86850U, 0xFF88B4D6U, 0xFF9AC4E6U}
#define FPS_GPU_CUBE_SLOT 0U
#define FPS_GPU_ZOMBIE_SLOT 1U
#define FPS_GPU_WEAPON_START 2U
#define FPS_GPU_ARMS_SLOT 8U
#define FPS_GPU_TARGET_SLOT 17U
#define FPS_GPU_MAG_AK47_SLOT 18U
#define FPS_GPU_MAG_P90_SLOT 19U
#define FPS_GPU_MAG_GLOCK_SLOT 20U
#define FPS_GPU_MAG_SNIPER_SLOT 21U
#define FPS_GPU_GRENADE_SLOT 22U
#define FPS_GPU_FLASHBANG_SLOT 23U
#define FPS_GPU_KAYAADAM_SLOT 24U
#define FPS_GPU_MUTANT_SLOT 25U
#define FPS_GPU_BRUTE_SLOT 26U
#define FPS_GPU_DOOR_SLOT 27U
#define FPS_GPU_TARGET_COLOR 0xFFF59E0BU
#define FPS_GPU_VERTEX_SHADER "@shaders://spirv/fps_mesh.vert.spv"
#define FPS_GPU_FRAGMENT_SHADER "@shaders://spirv/fps_mesh.frag.spv"
#define FPS_GPU_DECAL_VERTEX_SHADER "@shaders://spirv/fps_decal.vert.spv"
#define FPS_GPU_DECAL_FRAGMENT_SHADER "@shaders://spirv/fps_decal.frag.spv"
#define FPS_GPU_HUD_VERTEX_SHADER "@shaders://spirv/fps_hud.vert.spv"
#define FPS_GPU_HUD_FRAGMENT_SHADER "@shaders://spirv/fps_hud.frag.spv"
#define FPS_GPU_CUBE_VERTEX_COUNT 24U
#define FPS_GPU_CUBE_INDEX_COUNT 36U
#define FPS_GPU_WALL_Y_OVERLAP 0.02f
#define FPS_GPU_WALL_SEAM_INSET 0.001f
#define FPS_GPU_QUAD_VERTEX_COUNT 4U
#define FPS_GPU_QUAD_INDEX_COUNT 6U
#define FPS_GPU_QUAD_POSITIONS {{-0.5f,-0.5f,0.0f},{0.5f,-0.5f,0.0f},{0.5f,0.5f,0.0f},{-0.5f,0.5f,0.0f}}
#define FPS_GPU_QUAD_NORMALS {{0.0f,0.0f,1.0f},{0.0f,0.0f,1.0f},{0.0f,0.0f,1.0f},{0.0f,0.0f,1.0f}}
#define FPS_GPU_QUAD_UVS {{0.0f,1.0f},{1.0f,1.0f},{1.0f,0.0f},{0.0f,0.0f}}
#define FPS_GPU_QUAD_INDICES {0U, 1U, 2U, 0U, 2U, 3U}
#define FPS_GPU_TRACER_IB_OFFSET_0 0U
#define FPS_GPU_TRACER_IB_OFFSET_1 1U
#define FPS_GPU_TRACER_IB_OFFSET_2 2U
#define FPS_GPU_TRACER_IB_OFFSET_3 3U
#define FPS_GPU_TRACER_IB_OFFSET_4 4U
#define FPS_GPU_TRACER_IB_OFFSET_5 5U
#define FPS_GPU_CUBE_POSITIONS { \
    {-0.5f,-0.5f,-0.5f},{-0.5f,0.5f,-0.5f},{0.5f,0.5f,-0.5f},{0.5f,-0.5f,-0.5f}, \
    {-0.5f,-0.5f,0.5f},{0.5f,-0.5f,0.5f},{0.5f,0.5f,0.5f},{-0.5f,0.5f,0.5f}, \
    {-0.5f,-0.5f,-0.5f},{0.5f,-0.5f,-0.5f},{0.5f,-0.5f,0.5f},{-0.5f,-0.5f,0.5f}, \
    {-0.5f,0.5f,-0.5f},{-0.5f,0.5f,0.5f},{0.5f,0.5f,0.5f},{0.5f,0.5f,-0.5f}, \
    {-0.5f,-0.5f,-0.5f},{-0.5f,-0.5f,0.5f},{-0.5f,0.5f,0.5f},{-0.5f,0.5f,-0.5f}, \
    {0.5f,-0.5f,-0.5f},{0.5f,0.5f,-0.5f},{0.5f,0.5f,0.5f},{0.5f,-0.5f,0.5f}}
#define FPS_GPU_CUBE_NORMALS { \
    {0.0f,0.0f,-1.0f},{0.0f,0.0f,-1.0f},{0.0f,0.0f,-1.0f},{0.0f,0.0f,-1.0f}, \
    {0.0f,0.0f,1.0f},{0.0f,0.0f,1.0f},{0.0f,0.0f,1.0f},{0.0f,0.0f,1.0f}, \
    {0.0f,-1.0f,0.0f},{0.0f,-1.0f,0.0f},{0.0f,-1.0f,0.0f},{0.0f,-1.0f,0.0f}, \
    {0.0f,1.0f,0.0f},{0.0f,1.0f,0.0f},{0.0f,1.0f,0.0f},{0.0f,1.0f,0.0f}, \
    {-1.0f,0.0f,0.0f},{-1.0f,0.0f,0.0f},{-1.0f,0.0f,0.0f},{-1.0f,0.0f,0.0f}, \
    {1.0f,0.0f,0.0f},{1.0f,0.0f,0.0f},{1.0f,0.0f,0.0f},{1.0f,0.0f,0.0f}}
#define FPS_GPU_CUBE_INDICES { \
    0U,1U,2U,0U,2U,3U, 4U,5U,6U,4U,6U,7U, \
    8U,9U,10U,8U,10U,11U, 12U,13U,14U,12U,14U,15U, \
    16U,17U,18U,16U,18U,19U, 20U,21U,22U,20U,22U,23U}
#define FPS_GPU_ARMS_COLOR 0xFFC1A18AU
#define FPS_GPU_FULLSCREEN_VERTICES 3U

#define FPS_GPU_WHITE_PIXEL 0xFFFFFFFFU
#define FPS_GPU_FLAT_NORMAL_PIXEL 0xFFFF7F7FU

#define FPS_SKINNED_SLOT_ARMS 0U
#define FPS_SKINNED_SLOT_ZOMBIE 1U
#define FPS_SKINNED_MESH_COUNT 2U
#define FPS_GPU_SKINNED_VERTEX_SHADER "@shaders://spirv/fps_skinned.vert.spv"
#define FPS_GPU_SKINNED_FRAGMENT_SHADER "@shaders://spirv/fps_skinned.frag.spv"
#define FPS_GPU_ASSET_ARMS_SMESH "fps_arms_smesh"
#define FPS_GPU_ASSET_ZOMBIE_SMESH "fps_zombie_smesh"
#define FPS_GPU_ASSET_ARMS_SKEL "fps_arms_skel"
#define FPS_GPU_ASSET_ZOMBIE_SKEL "fps_zombie_skel"
#define FPS_GPU_ASSET_ARMS_IDLE "fps_arms_idle"
#define FPS_GPU_ASSET_ZOMBIE_IDLE "fps_zombie_idle"

#define FPS_GPU_SLOT_0 0U
#define FPS_GPU_SLOT_1 1U
#define FPS_GPU_SLOT_2 2U
#define FPS_GPU_SLOT_3 3U

#endif
