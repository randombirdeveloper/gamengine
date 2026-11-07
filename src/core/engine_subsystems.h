#ifndef CORE_ENGINE_SUBSYSTEMS_H
#define CORE_ENGINE_SUBSYSTEMS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/engine_subsystems_defs.h"
#include "ecs/ecs_world.h"
#include "input/input_device_state.h"
#include "memory/allocator.h"
#include "memory/frame_arena.h"
#include "physics/physics_2d/world_2d.h"
#include "physics/physics_3d/world_3d.h"
#include "renderer/core/framebuffer_present_pass.h"
#include "renderer/core/render_extract_system.h"
#include "renderer/core/render_graph.h"
#include "renderer/core/render_interpolation.h"
#include "renderer/passes_2d/sprite_batch_pass.h"
#include "renderer/passes_2d/tilemap_pass.h"
#include "renderer/passes_3d/debug_3d_pass.h"
#include "renderer/passes_3d/forward_lit_pass.h"
#include "renderer/passes_3d/shadow_depth_pass.h"
#include "renderer/passes_3d/skybox_pass.h"
#include "renderer/rhi/rhi_device.h"

typedef struct EngineSubsystems {
    Allocator *allocator;
    RhiDevice *rhi_dev;
    FrameArena frame_arena;
    EcsWorld ecs;
    World2D world2d;
    World3D world3d;
    RenderGraph render_graph;
    RenderInterpolation render_interp;
    ShadowDepthPass shadow_pass;
    ForwardLitPass forward_pass;
    SkyboxPass skybox_pass;
    SpriteBatchPass sprite_pass;
    TilemapPass tilemap_pass;
    Debug3DPass debug3d_pass;
    FramebufferPresentPass present_pass;
    ComponentTypeId transform_type;
    ComponentTypeId sprite_type;
    ComponentTypeId mesh_type;
    ComponentTypeId camera_type;
    ComponentTypeId rb2d_type;
    ComponentTypeId col2d_type;
    ComponentTypeId rb3d_type;
    ComponentTypeId col3d_type;
    bool has_frame_arena;
    bool has_ecs;
    bool has_world2d;
    bool has_world3d;
    bool has_render_graph;
    bool has_render_interp;
    bool has_render_passes;
    bool is_initialized;
} EngineSubsystems;

ENGINE_NODISCARD EngineResult engine_subsystems_init(
    EngineSubsystems *sub,
    Allocator *allocator,
    RhiDevice *rhi_dev);

EngineResult engine_subsystems_cleanup(
    EngineSubsystems *sub);

ENGINE_NODISCARD EngineResult engine_subsystems_execute_render_graph(
    EngineSubsystems *sub,
    RhiCmdList *cmd_list,
    const CameraFrameUniforms *camera,
    float alpha,
    float render_time_seconds);

void engine_subsystems_step_2d_player(
    EngineSubsystems *sub,
    float move_x,
    float move_y,
    bool jump,
    float dt);

void engine_subsystems_step_2d_from_input(
    EngineSubsystems *sub,
    const InputDeviceState *inp,
    float dt);

bool engine_subsystems_find_player_x(
    const EngineSubsystems *sub,
    float *out_player_x);

void engine_subsystems_render_2d_frame(
    const EngineSubsystems *sub,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height);

void engine_subsystems_render_2d_frame_interpolated(
    const EngineSubsystems *sub,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    float alpha);

#endif
