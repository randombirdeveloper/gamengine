#include "core/engine_subsystems.h"
#include <string.h>
#include "core/core_defs.h"
#include "math/transform3d.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "physics/physics_3d/collider_3d_component.h"
#include "renderer/core/camera_defs.h"
#include "renderer/passes_2d/sprite_component.h"
#include "renderer/passes_3d/mesh_3d_component.h"

static EngineResult reg_comp(EcsWorld *ecs, const char *name, size_t sz, size_t align, ComponentTypeId *out_id)
{
    ComponentDescriptor desc = { .name = name, .size = sz, .alignment = align };
    return ecs_world_register_component(ecs, &desc, out_id);
}

static EngineResult init_render_passes(EngineSubsystems *sub, Allocator *allocator, RhiDevice *rhi_dev)
{
    if (rhi_dev == NULL) { return ENGINE_RESULT_OK; }
    ShadowDepthPassDesc s_desc = {0};
    ForwardLitPassDesc f_desc = {.ambient_color = vec3_create(ENGINE_SUBSYSTEMS_F32_ONE, ENGINE_SUBSYSTEMS_F32_ONE, ENGINE_SUBSYSTEMS_F32_ONE), .ambient_intensity = ENGINE_SUBSYSTEMS_HALF_SCALE};
    SkyboxPassDesc k_desc = {0};
    SpriteBatchPassDesc sp_desc = {0};
    TilemapPassDesc tm_desc = {0};
    Debug3DPassDesc d_desc = {0};
    FramebufferPresentPassConfig p_cfg = {ENGINE_SUBSYSTEMS_DEFAULT_PRESENT_W, ENGINE_SUBSYSTEMS_DEFAULT_PRESENT_H, false};
    EngineResult res = shadow_depth_pass_init(&sub->shadow_pass, allocator, rhi_dev, &s_desc);
    if (engine_result_is_ok(res)) { res = forward_lit_pass_init(&sub->forward_pass, allocator, rhi_dev, &f_desc); }
    if (engine_result_is_ok(res)) { res = skybox_pass_init(&sub->skybox_pass, allocator, rhi_dev, &k_desc); }
    if (engine_result_is_ok(res)) { res = sprite_batch_pass_init(&sub->sprite_pass, allocator, rhi_dev, &sp_desc); }
    if (engine_result_is_ok(res)) { res = tilemap_pass_init(&sub->tilemap_pass, allocator, rhi_dev, &tm_desc); }
    if (engine_result_is_ok(res)) { res = debug_3d_pass_init(&sub->debug3d_pass, allocator, rhi_dev, &d_desc); }
    if (engine_result_is_ok(res)) { res = framebuffer_present_pass_init(&sub->present_pass, allocator, rhi_dev, &p_cfg); }
    if (engine_result_is_ok(res)) { res = render_graph_add_pass(&sub->render_graph, ENGINE_SUBSYSTEMS_PASS_SHADOW, shadow_depth_pass_get_vtable(&sub->shadow_pass), &sub->shadow_pass); }
    if (engine_result_is_ok(res)) { res = render_graph_add_pass(&sub->render_graph, ENGINE_SUBSYSTEMS_PASS_FORWARD, forward_lit_pass_get_vtable(&sub->forward_pass), &sub->forward_pass); }
    if (engine_result_is_ok(res)) { res = render_graph_add_pass(&sub->render_graph, ENGINE_SUBSYSTEMS_PASS_SKYBOX, skybox_pass_get_vtable(&sub->skybox_pass), &sub->skybox_pass); }
    if (engine_result_is_ok(res)) { res = render_graph_add_pass(&sub->render_graph, ENGINE_SUBSYSTEMS_PASS_SPRITE, &sub->sprite_pass.vtable, &sub->sprite_pass); }
    if (engine_result_is_ok(res)) { res = render_graph_add_pass(&sub->render_graph, ENGINE_SUBSYSTEMS_PASS_TILEMAP, &sub->tilemap_pass.vtable, &sub->tilemap_pass); }
    if (engine_result_is_ok(res)) { res = render_graph_add_pass(&sub->render_graph, ENGINE_SUBSYSTEMS_PASS_DEBUG3D, debug_3d_pass_get_vtable(&sub->debug3d_pass), &sub->debug3d_pass); }
    sub->has_render_passes = true;
    return res;
}

ENGINE_NODISCARD EngineResult engine_subsystems_init(EngineSubsystems *sub, Allocator *allocator, RhiDevice *rhi_dev)
{
    if (sub == NULL || allocator == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memset(sub, ENGINE_SUBSYSTEMS_MEMSET_ZERO, sizeof(EngineSubsystems));
    sub->allocator = allocator;
    sub->rhi_dev = rhi_dev;
    EngineResult res = frame_arena_create(allocator, ENGINE_SUBSYSTEMS_FRAME_ARENA_CAPACITY, ENGINE_SUBSYSTEMS_FRAME_ARENA_ALIGNMENT, &sub->frame_arena);
    if (engine_result_is_error(res)) { return res; }
    sub->has_frame_arena = true;
    res = ecs_world_init(&sub->ecs, allocator, ENGINE_SUBSYSTEMS_ECS_INITIAL_CAPACITY);
    if (engine_result_is_error(res)) { engine_subsystems_cleanup(sub); return res; }
    sub->has_ecs = true;
    typedef struct CompRegEntry { const char *name; size_t size; size_t align; ComponentTypeId *out_id; } CompRegEntry;
    const CompRegEntry entries[] = {
        { ENGINE_SUBSYSTEMS_NAME_TRANSFORM, sizeof(Transform3D), _Alignof(Transform3D), &sub->transform_type },
        { ENGINE_SUBSYSTEMS_NAME_SPRITE, sizeof(Sprite2DComponent), _Alignof(Sprite2DComponent), &sub->sprite_type },
        { ENGINE_SUBSYSTEMS_NAME_MESH, sizeof(StaticMesh3DComponent), _Alignof(StaticMesh3DComponent), &sub->mesh_type },
        { ENGINE_SUBSYSTEMS_NAME_CAMERA, sizeof(CameraComponent), _Alignof(CameraComponent), &sub->camera_type },
        { ENGINE_SUBSYSTEMS_NAME_RB2D, sizeof(RigidBody2DComponent), _Alignof(RigidBody2DComponent), &sub->rb2d_type },
        { ENGINE_SUBSYSTEMS_NAME_COL2D, sizeof(Collider2DComponent), _Alignof(Collider2DComponent), &sub->col2d_type },
        { ENGINE_SUBSYSTEMS_NAME_RB3D, sizeof(RigidBody3DComponent), _Alignof(RigidBody3DComponent), &sub->rb3d_type },
        { ENGINE_SUBSYSTEMS_NAME_COL3D, sizeof(Collider3DComponent), _Alignof(Collider3DComponent), &sub->col3d_type }
    };
    for (size_t i = INDEX_FIRST; i < sizeof(entries) / sizeof(entries[INDEX_FIRST]); i += INDEX_STEP) {
        res = reg_comp(&sub->ecs, entries[i].name, entries[i].size, entries[i].align, entries[i].out_id);
        if (engine_result_is_error(res)) { engine_subsystems_cleanup(sub); return res; }
    }
    res = world_2d_init(&sub->world2d, allocator, NULL, vec2_create(ENGINE_SUBSYSTEMS_GRAVITY_ZERO, ENGINE_SUBSYSTEMS_GRAVITY_2D_Y));
    if (engine_result_is_error(res)) { engine_subsystems_cleanup(sub); return res; }
    sub->has_world2d = true;
    res = world_3d_init(&sub->world3d, allocator, vec3_create(ENGINE_SUBSYSTEMS_GRAVITY_ZERO, ENGINE_SUBSYSTEMS_GRAVITY_3D_Y, ENGINE_SUBSYSTEMS_GRAVITY_ZERO));
    if (engine_result_is_error(res)) { engine_subsystems_cleanup(sub); return res; }
    sub->has_world3d = true;
    res = render_graph_init(&sub->render_graph, allocator);
    if (engine_result_is_error(res)) { engine_subsystems_cleanup(sub); return res; }
    sub->has_render_graph = true;
    res = render_interpolation_init(&sub->render_interp, allocator, ENGINE_SUBSYSTEMS_ECS_INITIAL_CAPACITY);
    if (engine_result_is_error(res)) { engine_subsystems_cleanup(sub); return res; }
    sub->has_render_interp = true;
    res = init_render_passes(sub, allocator, rhi_dev);
    if (engine_result_is_error(res)) { engine_subsystems_cleanup(sub); return res; }
    sub->is_initialized = true;
    return ENGINE_RESULT_OK;
}

EngineResult engine_subsystems_cleanup(EngineSubsystems *sub)
{
    if (sub == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (sub->has_render_passes) {
        engine_result_ignore(framebuffer_present_pass_cleanup(&sub->present_pass));
        engine_result_ignore(debug_3d_pass_cleanup(&sub->debug3d_pass));
        engine_result_ignore(tilemap_pass_cleanup(&sub->tilemap_pass));
        engine_result_ignore(sprite_batch_pass_cleanup(&sub->sprite_pass));
        engine_result_ignore(skybox_pass_cleanup(&sub->skybox_pass));
        engine_result_ignore(forward_lit_pass_cleanup(&sub->forward_pass));
        engine_result_ignore(shadow_depth_pass_cleanup(&sub->shadow_pass));
        sub->has_render_passes = false;
    }
    if (sub->has_render_interp) { render_interpolation_cleanup(&sub->render_interp); sub->has_render_interp = false; }
    if (sub->has_render_graph) { engine_result_ignore(render_graph_cleanup(&sub->render_graph)); sub->has_render_graph = false; }
    if (sub->has_world3d) { engine_result_ignore(world_3d_cleanup(&sub->world3d)); sub->has_world3d = false; }
    if (sub->has_world2d) { engine_result_ignore(world_2d_cleanup(&sub->world2d)); sub->has_world2d = false; }
    if (sub->has_ecs) { ecs_world_cleanup(&sub->ecs); sub->has_ecs = false; }
    if (sub->has_frame_arena) { engine_result_ignore(frame_arena_destroy(&sub->frame_arena)); sub->has_frame_arena = false; }
    sub->is_initialized = false;
    sub->allocator = NULL;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult engine_subsystems_execute_render_graph(
    EngineSubsystems *sub, RhiCmdList *cmd_list, const CameraFrameUniforms *camera, float alpha, float render_time_seconds)
{
    if (sub == NULL || !sub->has_render_graph || cmd_list == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (sub->has_render_passes) {
        engine_result_ignore(forward_lit_pass_clear(&sub->forward_pass));
        engine_result_ignore(sprite_batch_pass_clear(&sub->sprite_pass));
        engine_result_ignore(render_extract_system_meshes_interpolated(&sub->ecs, sub->transform_type, sub->mesh_type, sub->has_render_interp ? &sub->render_interp : NULL, alpha, &sub->forward_pass));
        engine_result_ignore(render_extract_system_sprites_interpolated(&sub->ecs, sub->transform_type, sub->sprite_type, sub->has_render_interp ? &sub->render_interp : NULL, alpha, &sub->sprite_pass));
    }
    RenderQueue queue = {0};
    EngineResult res = render_queue_init(&queue, sub->allocator, ENGINE_SUBSYSTEMS_RENDER_QUEUE_CAP);
    if (engine_result_is_error(res)) { return res; }
    RenderGraphContext ctx = {sub->rhi_dev, cmd_list, camera, &queue, NULL, alpha, render_time_seconds};
    res = render_graph_execute(&sub->render_graph, &ctx);
    engine_result_ignore(render_queue_cleanup(&queue));
    return res;
}

static const Transform3D *find_perspective_cam_tf(const EngineSubsystems *sub, EntityId *out_cam_id)
{
    const EcsWorld *w = &sub->ecs;
    if (sub->camera_type >= w->component_count) { return NULL; }
    const EcsSparseSet *set = &w->sparse_sets[sub->camera_type];
    for (size_t i = INDEX_FIRST; i < set->dense_count; i += INDEX_STEP) {
        EntityId id = set->dense_entities[i];
        const CameraComponent *cam = (const CameraComponent *)ecs_world_get(w, id, sub->camera_type);
        const Transform3D *tf = (const Transform3D *)ecs_world_get(w, id, sub->transform_type);
        if (cam != NULL && tf != NULL && cam->projection_type == CAMERA_PROJECTION_PERSPECTIVE) {
            if (out_cam_id != NULL) { *out_cam_id = id; }
            return tf;
        }
    }
    return NULL;
}

void engine_subsystems_step_2d_player(EngineSubsystems *sub, float move_x, float move_y, bool jump, float dt)
{
    if (sub == NULL || !sub->has_ecs) { return; }
    sub->world2d.gravity.y = ENGINE_SUBSYSTEMS_PIXEL_GRAVITY_Y;
    EcsWorld *w = &sub->ecs;
    RigidBody2DComponent *player_rb = NULL;
    RigidBody2DComponent *fallback_rb = NULL;
    if (sub->rb2d_type < w->component_count) {
        const EcsSparseSet *rb_set = &w->sparse_sets[sub->rb2d_type];
        for (size_t i = INDEX_FIRST; i < rb_set->dense_count; i += INDEX_STEP) {
            EntityId id = rb_set->dense_entities[i];
            RigidBody2DComponent *rb = (RigidBody2DComponent *)ecs_world_get_mut(w, id, sub->rb2d_type);
            if (rb == NULL || rb->type != BODY_TYPE_2D_DYNAMIC) { continue; }
            if (rb->is_player && player_rb == NULL) { player_rb = rb; }
            else if (!rb->is_enemy && fallback_rb == NULL) { fallback_rb = rb; }
            else if (rb->is_enemy && rb->linear_velocity.x == ENGINE_SUBSYSTEMS_GRAVITY_ZERO) {
                rb->linear_velocity.x = -ENGINE_SUBSYSTEMS_PLAYER_MOVE_SPEED * ENGINE_SUBSYSTEMS_HALF_SCALE;
            }
        }
    }
    RigidBody2DComponent *active_rb = (player_rb != NULL) ? player_rb : fallback_rb;
    if (active_rb != NULL) {
        active_rb->linear_velocity.x = move_x * ENGINE_SUBSYSTEMS_PLAYER_MOVE_SPEED;
        if (jump && active_rb->linear_velocity.y >= -ENGINE_SUBSYSTEMS_JUMP_VEL_THRESHOLD && active_rb->linear_velocity.y <= ENGINE_SUBSYSTEMS_JUMP_VEL_THRESHOLD) {
            active_rb->linear_velocity.y = ENGINE_SUBSYSTEMS_PLAYER_JUMP_SPEED;
        }
        return;
    }
    if (move_x == ENGINE_SUBSYSTEMS_GRAVITY_ZERO && move_y == ENGINE_SUBSYSTEMS_GRAVITY_ZERO) { return; }
    EntityId persp_id = {0};
    if (find_perspective_cam_tf(sub, &persp_id) != NULL) {
        Transform3D *cam_tf = (Transform3D *)ecs_world_get_mut(w, persp_id, sub->transform_type);
        if (cam_tf != NULL) {
            cam_tf->position.x += move_x * ENGINE_SUBSYSTEMS_PLAYER_3D_SPEED * dt;
            cam_tf->position.z += move_y * ENGINE_SUBSYSTEMS_PLAYER_3D_SPEED * dt;
            return;
        }
    }
    for (size_t i = INDEX_FIRST; i < w->entity_pool.capacity; i += INDEX_STEP) {
        if (w->entity_pool.alive_flags[i] != ECS_FLAG_ALIVE) { continue; }
        EntityId id = { .index = (uint32_t)i, .generation = w->entity_pool.generations[i] };
        if (ecs_world_has(w, id, sub->camera_type)) { continue; }
        Transform3D *tf = (Transform3D *)ecs_world_get_mut(w, id, sub->transform_type);
        if (tf != NULL) {
            tf->position.x += move_x * ENGINE_SUBSYSTEMS_PLAYER_MOVE_SPEED * dt;
            tf->position.y += move_y * ENGINE_SUBSYSTEMS_PLAYER_MOVE_SPEED * dt;
            break;
        }
    }
}

bool engine_subsystems_find_player_x(const EngineSubsystems *sub, float *out_player_x)
{
    if (sub == NULL || !sub->has_ecs || out_player_x == NULL) { return false; }
    const EcsWorld *w = &sub->ecs;
    float fallback_x = ENGINE_SUBSYSTEMS_GRAVITY_ZERO;
    bool has_fallback = false;
    if (sub->rb2d_type < w->component_count) {
        const EcsSparseSet *set = &w->sparse_sets[sub->rb2d_type];
        for (size_t i = INDEX_FIRST; i < set->dense_count; i += INDEX_STEP) {
            EntityId id = set->dense_entities[i];
            const RigidBody2DComponent *rb = (const RigidBody2DComponent *)ecs_world_get(w, id, sub->rb2d_type);
            const Transform3D *tf = (const Transform3D *)ecs_world_get(w, id, sub->transform_type);
            if (rb != NULL && tf != NULL) {
                if (rb->is_player) { *out_player_x = tf->position.x; return true; }
                if (!rb->is_enemy && !has_fallback) { fallback_x = tf->position.x; has_fallback = true; }
            }
        }
    }
    if (has_fallback) { *out_player_x = fallback_x; return true; }
    const Transform3D *persp_tf = find_perspective_cam_tf(sub, NULL);
    if (persp_tf != NULL) { *out_player_x = persp_tf->position.x; return true; }
    return false;
}

void engine_subsystems_render_2d_frame_interpolated(const EngineSubsystems *sub, uint32_t *pixels, uint32_t width, uint32_t height, float alpha)
{
    if (sub == NULL || !sub->has_ecs || pixels == NULL || width == U32_ZERO || height == U32_ZERO) { return; }
    for (uint32_t i = U32_ZERO; i < width * height; i += U32_ONE) { pixels[i] = ENGINE_SUBSYSTEMS_BG_COLOR; }
    EntityId persp_id = {0};
    const Transform3D *persp_tf_src = find_perspective_cam_tf(sub, &persp_id);
    Transform3D persp_tf_val = {0};
    const Transform3D *persp_tf = NULL;
    if (persp_tf_src != NULL) {
        persp_tf_val = *persp_tf_src;
        if (sub->has_render_interp) { engine_result_ignore(render_interpolation_evaluate(&sub->render_interp, persp_id, persp_tf_src, alpha, &persp_tf_val)); }
        persp_tf = &persp_tf_val;
    }
    float cam_x = ENGINE_SUBSYSTEMS_GRAVITY_ZERO;
    (void)engine_subsystems_find_player_x(sub, &cam_x);
    const EcsWorld *world = &sub->ecs;
    if (sub->transform_type >= world->component_count) { return; }
    const EcsSparseSet *set = &world->sparse_sets[sub->transform_type];
    for (size_t i = INDEX_FIRST; i < set->dense_count; i += INDEX_STEP) {
        EntityId id = set->dense_entities[i];
        const Transform3D *tf_src = (const Transform3D *)ecs_world_get(world, id, sub->transform_type);
        const Sprite2DComponent *sp = (const Sprite2DComponent *)ecs_world_get(world, id, sub->sprite_type);
        if (tf_src == NULL || (sp != NULL && !sp->visible) || (persp_tf != NULL && id.index == persp_id.index)) { continue; }
        Transform3D tf_val = *tf_src;
        if (sub->has_render_interp) {
            engine_result_ignore(render_interpolation_evaluate(&sub->render_interp, id, tf_src, alpha, &tf_val));
        }
        const Transform3D *tf = &tf_val;
        float sx = (tf->scale.x > ENGINE_SUBSYSTEMS_GRAVITY_ZERO) ? tf->scale.x : ENGINE_SUBSYSTEMS_F32_ONE;
        float sy = (tf->scale.y > ENGINE_SUBSYSTEMS_GRAVITY_ZERO) ? tf->scale.y : ENGINE_SUBSYSTEMS_F32_ONE;
        int32_t rw = I32_ZERO, rh = I32_ZERO, cx = I32_ZERO, cy = I32_ZERO;
        if (persp_tf != NULL) {
            float rel_z = tf->position.z - persp_tf->position.z;
            if (rel_z <= ENGINE_SUBSYSTEMS_3D_NEAR_Z || (sy < ENGINE_SUBSYSTEMS_HALF_SCALE && sx >= ENGINE_SUBSYSTEMS_3D_FLOOR_SCALE)) { continue; }
            float inv_z = ENGINE_SUBSYSTEMS_3D_FOCAL_PX / rel_z;
            rw = (int32_t)(sx * inv_z);
            rh = (int32_t)(sy * inv_z);
            cx = (int32_t)((float)width * ENGINE_SUBSYSTEMS_HALF_SCALE + (tf->position.x - persp_tf->position.x) * inv_z) - rw / (int32_t)U32_TWO;
            cy = (int32_t)((float)height * ENGINE_SUBSYSTEMS_HALF_SCALE - (tf->position.y - persp_tf->position.y) * inv_z) - rh / (int32_t)U32_TWO;
        } else {
            rw = (int32_t)((sp != NULL && sp->size.x > ENGINE_SUBSYSTEMS_GRAVITY_ZERO) ? sp->size.x : (ENGINE_SUBSYSTEMS_SPRITE_DEFAULT_PX * sx));
            rh = (int32_t)((sp != NULL && sp->size.y > ENGINE_SUBSYSTEMS_GRAVITY_ZERO) ? sp->size.y : (ENGINE_SUBSYSTEMS_SPRITE_DEFAULT_PX * sy));
            cx = (int32_t)((float)width * ENGINE_SUBSYSTEMS_HALF_SCALE + (tf->position.x - cam_x)) - rw / (int32_t)U32_TWO;
            cy = (int32_t)((float)height * ENGINE_SUBSYSTEMS_HALF_SCALE - tf->position.y) - rh / (int32_t)U32_TWO;
        }
        uint32_t col = (sp != NULL) ? (((uint32_t)(sp->color_tint.w * ENGINE_SUBSYSTEMS_COLOR_BYTE_MAX) << ENGINE_SUBSYSTEMS_ALPHA_SHIFT) | ((uint32_t)(sp->color_tint.x * ENGINE_SUBSYSTEMS_COLOR_BYTE_MAX) << ENGINE_SUBSYSTEMS_RED_SHIFT) | ((uint32_t)(sp->color_tint.y * ENGINE_SUBSYSTEMS_COLOR_BYTE_MAX) << ENGINE_SUBSYSTEMS_GREEN_SHIFT) | (uint32_t)(sp->color_tint.z * ENGINE_SUBSYSTEMS_COLOR_BYTE_MAX)) : ENGINE_SUBSYSTEMS_DEFAULT_TINT;
        for (int32_t py = cy; py < cy + rh; py++) {
            for (int32_t px = cx; py >= I32_ZERO && py < (int32_t)height && px < cx + rw; px++) {
                if (px >= I32_ZERO && px < (int32_t)width) { pixels[(uint32_t)py * width + (uint32_t)px] = col; }
            }
        }
    }
}

void engine_subsystems_render_2d_frame(const EngineSubsystems *sub, uint32_t *pixels, uint32_t width, uint32_t height)
{
    engine_subsystems_render_2d_frame_interpolated(sub, pixels, width, height, ENGINE_SUBSYSTEMS_F32_ONE);
}

void engine_subsystems_step_2d_from_input(EngineSubsystems *sub, const InputDeviceState *inp, float dt)
{
    if (sub == NULL || inp == NULL) { return; }
    float d = (inp->current_keys[PLATFORM_SCANCODE_D] || inp->current_keys[PLATFORM_SCANCODE_RIGHT]) ? ENGINE_SUBSYSTEMS_F32_ONE : ENGINE_SUBSYSTEMS_GRAVITY_ZERO;
    float a = (inp->current_keys[PLATFORM_SCANCODE_A] || inp->current_keys[PLATFORM_SCANCODE_LEFT]) ? ENGINE_SUBSYSTEMS_F32_ONE : ENGINE_SUBSYSTEMS_GRAVITY_ZERO;
    float w = (inp->current_keys[PLATFORM_SCANCODE_W] || inp->current_keys[PLATFORM_SCANCODE_UP]) ? ENGINE_SUBSYSTEMS_F32_ONE : ENGINE_SUBSYSTEMS_GRAVITY_ZERO;
    float s = (inp->current_keys[PLATFORM_SCANCODE_S] || inp->current_keys[PLATFORM_SCANCODE_DOWN]) ? ENGINE_SUBSYSTEMS_F32_ONE : ENGINE_SUBSYSTEMS_GRAVITY_ZERO;
    bool jump = inp->current_keys[PLATFORM_SCANCODE_SPACE] || inp->current_keys[PLATFORM_SCANCODE_W] || inp->current_keys[PLATFORM_SCANCODE_UP];
    engine_subsystems_step_2d_player(sub, d - a, w - s, jump, dt);
}
