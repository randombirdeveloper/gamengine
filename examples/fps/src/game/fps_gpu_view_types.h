#ifndef GAME_FPS_GPU_VIEW_TYPES_H
#define GAME_FPS_GPU_VIEW_TYPES_H

#include "game/fps_gpu_view.h"
#include "game/fps_gpu_view_defs.h"
#include "game/fps_gpu_lighting_defs.h"
#include "game/fps_render_settings.h"
#include "game/fps_shop_defs.h"
#include "game/fps_animation_presentation.h"
#include "game/fps_hud_model.h"
#include "game/fps_hud_texts.h"
#include "game/fps_impact_pool.h"
#include "game/fps_magazine_props.h"
#include "game/fps_muzzle_effects.h"
#include "renderer/passes_3d/decal_pass.h"
#include "renderer/passes_3d/mesh_gpu.h"
#include "renderer/passes_3d/passes_3d_defs.h"
#include "renderer/passes_3d/skinned_mesh_pass_defs.h"
#include "renderer/passes_3d/tracer_pass.h"
#include "math/mat4.h"

typedef struct AssetFontAtlas AssetFontAtlas;
typedef struct FpsUiRenderer FpsUiRenderer;

struct FpsGpuView {
    Allocator *allocator;
    RhiDevice *device;
    RhiCmdList commands;
    RhiPipelineHandle pipeline;
    RhiPipelineHandle decal_pipeline;
    RhiPipelineHandle effect_pipeline;
    RhiPipelineHandle alpha_effect_pipeline;
    RhiPipelineHandle hud_pipeline;
    RhiPipelineHandle skinned_pipeline;
    RhiPipelineHandle thermal_pipeline;
    RhiPipelineHandle lit_pipeline;
    RhiPipelineHandle lit_skinned_pipeline;
    RhiPipelineHandle lit_decal_pipeline;
    FpsGpuLightingUniforms lighting_uniforms;
    float player_illumination;
    bool has_room_lighting;
    bool world_lighting;
    bool lamp_emissive;
    RhiPipelineHandle thermal_skinned_pipeline;
    Vec4 thermal_surface;
    RhiPipelineHandle ui_pipeline;
    RhiTextureHandle depth;
    RhiTextureHandle hud;
    RhiSamplerHandle sampler;
    RhiSamplerHandle ui_sampler;
    RhiTextureHandle albedos[FPS_GPU_MESH_COUNT];
    RhiTextureHandle flash_albedo;
    RhiTextureHandle flat_normal_texture;
    RhiTextureHandle graffiti_albedo;
    RhiTextureHandle decal_albedos[DECAL_PASS_MATERIAL_COUNT];
    RhiTextureHandle decal_normals[DECAL_PASS_MATERIAL_COUNT];
    RhiTextureHandle landing_bg_texture;
    RhiTextureHandle shop_images[FPS_SHOP_ITEM_COUNT];
    RhiTextureHandle font_texture_regular;
    RhiTextureHandle font_texture_bold;
    AssetFontAtlas *font_regular;
    AssetFontAtlas *font_bold;
    FpsUiRenderer *ui_renderer;
    MeshGpu meshes[FPS_GPU_MESH_COUNT];
    MeshGpu skinned_meshes[FPS_SKINNED_MESH_COUNT];
    MeshGpu quad_mesh;
    RhiBufferHandle tracer_vb;
    RhiBufferHandle tracer_ib;
    Vertex3D tracer_staging_vertices[FPS_EFFECTS_MAX_TRACERS * TRACER_PASS_VERTICES_PER_RIBBON];
    RhiBufferHandle decal_vb;
    RhiBufferHandle decal_ib;
    Vertex3D decal_staging_vertices[FPS_DECAL_DEFAULT_CAPACITY * DECAL_PASS_MAX_POLY_VERTS];
    uint32_t decal_staging_indices[FPS_DECAL_DEFAULT_CAPACITY * DECAL_PASS_MAX_POLY_INDICES];
    Mat4 arms_palette[SKINNED_MESH_MAX_JOINTS];
    Mat4 monster_palettes[FPS_MONSTER_MAX_COUNT][SKINNED_MESH_MAX_JOINTS];
    Mat4 monster_postures[FPS_MONSTER_MAX_COUNT];
    FpsAnimationPresentation *animation;
    uint32_t arms_joint_count;
    uint32_t zombie_joint_count;
    bool has_arms_skinned;
    bool has_zombie_skinned;
    FpsMuzzleEffects effects;
    FpsImpactPool impact_pool;
    FpsMagazinePool magazine_pool;
    FpsHudModel hud_model;
    DecalPassInstance decal_instances[FPS_DECAL_DEFAULT_CAPACITY];
    TracerLineInstance tracer_instances[FPS_EFFECTS_MAX_TRACERS];
    BillboardCubeInstance flash_instances[FPS_EFFECTS_MAX_FLASHES];
    BillboardCubeInstance particle_instances[FPS_EFFECTS_MAX_PARTICLES];
    uint32_t *hud_pixels;
    uint32_t width;
    uint32_t height;
    uint32_t hud_width;
    uint32_t hud_height;
    Mat4 view_projection;
    FpsRenderSettings settings;
    const FpsHudTexts *hud_texts;
    const struct InputActionMap *action_map;
    struct I18nContext *i18n;
    uint64_t current_frame_id;
    uint64_t last_consumed_frame_id;
    float frame_delta_time;
    bool has_frame_clock;
    bool hud_timers_updated_in_tick;
    float last_delta_time;
};

typedef GpuObjectUniforms3D FpsGpuObjectUniforms;

#endif
