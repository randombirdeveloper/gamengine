#ifndef GAME_FPS_GPU_LIGHTING_DEFS_H
#define GAME_FPS_GPU_LIGHTING_DEFS_H
#include "game/fps_room_light_defs.h"
#include "math/vec4.h"
#define FPS_GPU_LIT_FRAGMENT_SHADER "@shaders://spirv/fps_lit.frag.spv"
#define FPS_GPU_LIT_DECAL_FRAGMENT_SHADER "@shaders://spirv/fps_lit_decal.frag.spv"
#define FPS_GPU_LAMP_CASE_COLOR (0xFF343940U)
#define FPS_GPU_LAMP_LIT_COLOR (0xFFFFF3CDU)
#define FPS_GPU_LAMP_BROKEN_COLOR (0xFF101012U)
#define FPS_GPU_LAMP_EMISSIVE_ALPHA (2.0f)
#define FPS_GPU_FLASHLIGHT_COS_CUTOFF (0.86f)
typedef struct FpsGpuLightingUniforms {
    Vec4 room_min[FPS_ROOM_LIGHT_COUNT];
    Vec4 room_max[FPS_ROOM_LIGHT_COUNT];
    Vec4 lamps[FPS_ROOM_LIGHT_COUNT];
    Vec4 eye;
    Vec4 response;
    Vec4 flashlight_dir;
} FpsGpuLightingUniforms;
#endif
