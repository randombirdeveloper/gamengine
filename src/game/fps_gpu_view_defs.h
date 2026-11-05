#ifndef GAME_FPS_GPU_VIEW_DEFS_H
#define GAME_FPS_GPU_VIEW_DEFS_H

#define FPS_GPU_MESH_COUNT 25U
#define FPS_GPU_PROP_START 12U
#define FPS_GPU_PROP_COLOR 0xFF92A3ADU
#define FPS_GPU_REED_WALL_COLOR 0xFFD4AC58U
#define FPS_GPU_DOOR_COLOR 0xFF485C69U
#define FPS_GPU_LOCKED_DOOR_COLOR 0xFF673B3BU
#define FPS_GPU_CUBE_SLOT 0U
#define FPS_GPU_ZOMBIE_SLOT 1U
#define FPS_GPU_WEAPON_START 2U
#define FPS_GPU_ARMS_SLOT 7U
#define FPS_GPU_TARGET_SLOT 16U
#define FPS_GPU_MAG_AK47_SLOT 17U
#define FPS_GPU_MAG_P90_SLOT 18U
#define FPS_GPU_MAG_GLOCK_SLOT 19U
#define FPS_GPU_GRENADE_SLOT 20U
#define FPS_GPU_FLASHBANG_SLOT 21U
#define FPS_GPU_KAYAADAM_SLOT 22U
#define FPS_GPU_MUTANT_SLOT 23U
#define FPS_GPU_BRUTE_SLOT 24U
#define FPS_GPU_TARGET_COLOR 0xFFF59E0BU
#define FPS_GPU_VERTEX_SHADER "@shaders://spirv/fps_mesh.vert.spv"
#define FPS_GPU_FRAGMENT_SHADER "@shaders://spirv/fps_mesh.frag.spv"
#define FPS_GPU_DECAL_VERTEX_SHADER "@shaders://spirv/fps_decal.vert.spv"
#define FPS_GPU_DECAL_FRAGMENT_SHADER "@shaders://spirv/fps_decal.frag.spv"
#define FPS_GPU_HUD_VERTEX_SHADER "@shaders://spirv/fps_hud.vert.spv"
#define FPS_GPU_HUD_FRAGMENT_SHADER "@shaders://spirv/fps_hud.frag.spv"
#define FPS_GPU_CUBE_VERTEX_COUNT 8U
#define FPS_GPU_CUBE_INDEX_COUNT 36U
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
#define FPS_GPU_CUBE_POSITIONS {{-0.5f,-0.5f,-0.5f},{0.5f,-0.5f,-0.5f},{0.5f,0.5f,-0.5f},{-0.5f,0.5f,-0.5f},{-0.5f,-0.5f,0.5f},{0.5f,-0.5f,0.5f},{0.5f,0.5f,0.5f},{-0.5f,0.5f,0.5f}}
#define FPS_GPU_CUBE_INDICES {0U,2U,1U,0U,3U,2U,4U,5U,6U,4U,6U,7U,0U,1U,5U,0U,5U,4U,3U,7U,6U,3U,6U,2U,0U,4U,7U,0U,7U,3U,1U,2U,6U,1U,6U,5U}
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
