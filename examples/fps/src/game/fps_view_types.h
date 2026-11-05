#ifndef GAME_FPS_VIEW_TYPES_H
#define GAME_FPS_VIEW_TYPES_H
#include "game/fps_view.h"
#include "assets/mesh_3d_types.h"
#include "game/fps_hud_texts.h"
struct FpsView {
    Allocator *allocator;
    uint32_t width;
    uint32_t height;
    uint32_t *pixels;
    float *depth_buffer;
    float elapsed_time;
    float hit_flash_timer;
    uint32_t prev_kills;
    const FpsHudTexts *hud_texts;
    AssetMesh3D *zombie_mesh;
    AssetMesh3D *ak47_mesh;
    AssetMesh3D *door_mesh;
    AssetMesh3D *char_mesh;
    AssetMesh3D *target_mesh;
};

#endif
